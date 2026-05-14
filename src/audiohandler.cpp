#include "audiohandler.h"
#include "sdcard.h"
#include "config.h"
#include "AudioTools.h"
#include "AudioTools/AudioCodecs/CodecMP3Helix.h"
#include "AudioTools/AudioCodecs/CodecWAV.h"

AudioHandler audio;

static I2SStream i2s;
static VolumeStream volume(i2s);
static MP3DecoderHelix mp3Decoder;
static WAVDecoder wavDecoder;
static EncodedAudioStream outMp3(&volume, &mp3Decoder);
static EncodedAudioStream outWav(&volume, &wavDecoder);
static StreamCopy copier;
static File audioFile;

static TaskHandle_t    s_radioTask     = nullptr;
static volatile bool   s_radioTaskStop = false;
static volatile bool   s_radioStreamDrop = false;

static void radioLoopTask(void*) {
  unsigned long noDataSince = 0;
  while (!s_radioTaskStop) {
    if (audio.isPlaying()) {
      if (copier.copy()) {
        noDataSince = 0;
      } else {
        vTaskDelay(pdMS_TO_TICKS(1));
        if (noDataSince == 0) noDataSince = millis();
        else if (!s_radioStreamDrop && millis() - noDataSince > 5000)
          s_radioStreamDrop = true;
      }
    } else {
      noDataSince = 0;
      vTaskDelay(pdMS_TO_TICKS(20));
    }
  }
  s_radioTask = nullptr;
  vTaskDelete(nullptr);
}

// Signal the radio task to exit and wait for it to finish its current
// copier.copy() call before returning, so the I2S driver is in a clean state.
static void killRadioTask() {
  if (!s_radioTask) return;
  s_radioTaskStop = true;
  unsigned long t = millis();
  while (s_radioTask && millis() - t < 2000) vTaskDelay(pdMS_TO_TICKS(5));
  if (s_radioTask) { vTaskDelete(s_radioTask); s_radioTask = nullptr; } // safety fallback
  s_radioTaskStop = false;
}

bool AudioHandler::begin() {
  Serial.print("Audio init... ");

  auto cfg = i2s.defaultConfig(TX_MODE);
  cfg.pin_bck = I2S_BCLK;
  cfg.pin_ws = I2S_LRC;
  cfg.pin_data = I2S_DOUT;
  cfg.buffer_size = 512;
  cfg.buffer_count = 16;
  i2s.begin(cfg);

  volume.begin(cfg);
  volume.setVolume(currentVolume);

  outMp3.begin();
  outWav.begin();

  Serial.println("OK");
  return true;
}

bool AudioHandler::play(const char* path) {
  trackCount = 1;
  currentTrack = 0;
  playlist[0] = String(path);
  paused = false;
  
  return playTrack(0);
}

bool AudioHandler::playFolder(const char* folder) {
  trackCount = sdCard.getAudioFiles(folder, playlist, MAX_TRACKS);

  if (trackCount == 0) {
    Serial.printf("Keine Audiodateien in: %s\n", folder);
    return false;
  }

  Serial.printf("Playlist: %d Dateien in %s\n", trackCount, folder);
  currentFolder = String(folder);
  currentTrack = 0;
  paused = false;

  return playTrack(0);
}

// ── ID3 tag reading ───────────────────────────────────────────────────────────

static String latin1ToUtf8(const uint8_t* buf, int len) {
  String out;
  for (int i = 0; i < len && buf[i]; i++) {
    uint8_t c = buf[i];
    if (c < 0x80) { out += (char)c; }
    else { out += (char)(0xC0|(c>>6)); out += (char)(0x80|(c&0x3F)); }
  }
  return out;
}

static String utf16ToUtf8(const uint8_t* buf, int len, bool bigEndian) {
  String out;
  for (int i = 0; i + 1 < len; i += 2) {
    uint16_t cp = bigEndian ? ((uint16_t)buf[i]<<8|buf[i+1])
                            : ((uint16_t)buf[i+1]<<8|buf[i]);
    if (cp == 0) break;
    if      (cp < 0x80)  { out += (char)cp; }
    else if (cp < 0x800) { out += (char)(0xC0|(cp>>6)); out += (char)(0x80|(cp&0x3F)); }
    else { out += (char)(0xE0|(cp>>12)); out += (char)(0x80|((cp>>6)&0x3F)); out += (char)(0x80|(cp&0x3F)); }
  }
  return out;
}

// Returns ID3v2 TIT2 as UTF-8, or "" if not found/not an ID3v2 file.
static String readID3v2Title(File& f) {
  uint8_t h[10];
  f.seek(0);
  if (f.read(h, 10) < 10) return "";
  if (h[0]!='I'||h[1]!='D'||h[2]!='3'||h[3]<2||h[3]>=5) return "";

  bool v4 = (h[3]==4);
  uint32_t tagEnd = 10 + (((uint32_t)(h[6]&0x7F)<<21)|((uint32_t)(h[7]&0x7F)<<14)|
                           ((uint32_t)(h[8]&0x7F)<< 7)| (uint32_t)(h[9]&0x7F));
  if (h[5]&0x40) { // extended header present
    uint8_t eh[4]; if (f.read(eh,4)<4) return "";
    uint32_t ehs=((uint32_t)eh[0]<<24)|((uint32_t)eh[1]<<16)|((uint32_t)eh[2]<<8)|eh[3];
    f.seek(10+ehs);
  }

  uint32_t pos = f.position();
  while (pos + 10 <= tagEnd) {
    uint8_t fh[10]; if (f.read(fh,10)<10) break;
    if (fh[0]==0) break; // padding

    uint32_t fsz = v4
      ? (((uint32_t)(fh[4]&0x7F)<<21)|((uint32_t)(fh[5]&0x7F)<<14)|
         ((uint32_t)(fh[6]&0x7F)<< 7)| (uint32_t)(fh[7]&0x7F))
      : (((uint32_t)fh[4]<<24)|((uint32_t)fh[5]<<16)|
         ((uint32_t)fh[6]<< 8)| (uint32_t)fh[7]);

    bool isTIT2 = (fh[0]=='T'&&fh[1]=='I'&&fh[2]=='T'&&fh[3]=='2');
    if (isTIT2 && fsz>=1 && fsz<=512) {
      uint8_t enc = f.read();
      uint32_t dlen = fsz - 1;
      uint8_t buf[256]; buf[0]=0;
      uint32_t got = f.read(buf, min(dlen,(uint32_t)255)); buf[got]=0;

      String title;
      if (enc==0) { title = latin1ToUtf8(buf, got); }                   // ISO-8859-1
      else if (enc==3) { title = String((char*)buf); }                   // UTF-8
      else {  // UTF-16 with or without BOM
        int start = (got>=2 && (buf[0]==0xFF||buf[0]==0xFE)) ? 2 : 0;
        bool be   = (got>=2 && buf[0]==0xFE && buf[1]==0xFF);
        title = utf16ToUtf8(buf+start, got-start, be);
      }
      title.trim();
      return title;
    }
    pos += 10 + fsz;
    f.seek(pos);
  }
  return "";
}

// Returns ID3v1 title as UTF-8, or "" if no ID3v1 tag.
static String readID3v1Title(File& f) {
  size_t sz = f.size();
  if (sz < 128) return "";
  f.seek(sz - 128);
  uint8_t tag[128]; if (f.read(tag,128)<128) return "";
  if (tag[0]!='T'||tag[1]!='A'||tag[2]!='G') return "";
  int len=30; while(len>0&&(tag[3+len-1]==' '||tag[3+len-1]==0)) len--;
  return latin1ToUtf8(tag+3, len);
}

// Returns best available title as UTF-8, then resets file to position 0.
static String readID3Title(File& f) {
  String t = readID3v2Title(f);
  if (t.length()==0) t = readID3v1Title(f);
  f.seek(0);
  return t;
}

bool AudioHandler::playTrack(int index) {
  if (index < 0 || index >= trackCount) return false;

  killRadioTask();
  radioMode = false;
  playing   = false; // safe default: any early return leaves audio stopped

  if (audioFile) audioFile.close();
  
  currentTrack = index;
  const char* path = playlist[currentTrack].c_str();

  // Extract filename without path and extension for display
  String p = String(path);
  int slash = p.lastIndexOf('/');
  int dot = p.lastIndexOf('.');
  if (dot < 0 || dot < slash) dot = p.length();
  currentTrackName = p.substring(slash + 1, dot);
  
  audioFile = sdCard.openFile(path);
  if (!audioFile) {
    return false;
  }

  String filename = String(path);
  filename.toLowerCase();
  isWavFile = filename.endsWith(".wav");

  // Try ID3 title for MP3; readID3Title() resets file pos to 0 afterwards
  if (!isWavFile) {
    String id3 = readID3Title(audioFile);
    if (id3.length() > 0) currentTrackName = id3;
  }

  if (isWavFile) {
    copier.begin(outWav, audioFile);
  } else {
    mp3Decoder.begin(); // reinit only the decoder, not the I2S chain
    copier.begin(outMp3, audioFile);
  }

  playing = true;
  paused = false;
  Serial.printf("Spiele [%d/%d]: %s\n", currentTrack + 1, trackCount, path);
  return true;
}

void AudioHandler::beginRadioStream(Stream& src, const String& stationName) {
  killRadioTask();
  if (audioFile) audioFile.close();
  mp3Decoder.begin(); // reinit only the Helix decoder, not the I2S chain
  radioMode = true;
  radioTitle = "";
  currentTrackName = stationName;
  currentFolder = "";
  trackCount = 0;
  copier.begin(outMp3, src);
  playing = true;
  paused = false;
  xTaskCreatePinnedToCore(radioLoopTask, "radio", 8192, nullptr, 5, &s_radioTask, 0);
}

void AudioHandler::freeDecoderHeap() {
  mp3Decoder.end(); // releases ~29 KB Helix context — call before WiFi/SSL to ease heap pressure
}

bool AudioHandler::checkStreamDrop() {
  if (!s_radioStreamDrop) return false;
  s_radioStreamDrop = false;
  return true;
}

void AudioHandler::setRadioMode(bool r) { radioMode = r; }
void AudioHandler::setRadioTitle(const String& t) { radioTitle = t; }

void AudioHandler::stop() {
  killRadioTask();
  s_radioStreamDrop = false;
  if (audioFile) audioFile.close();
  radioMode = false;
  playing = false;
  paused  = false;
  Serial.println("Gestoppt");
}

void AudioHandler::pause() {
  if (playing && !paused) {
    paused = true;
    Serial.println("Pausiert");
  }
}

void AudioHandler::resume() {
  if (playing && paused) {
    paused = false;
    Serial.println("Fortgesetzt");
  }
}

void AudioHandler::togglePause() {
  if (!playing) return;
  
  if (paused) {
    resume();
  } else {
    pause();
  }
}

void AudioHandler::next() {
  if (currentTrack < trackCount - 1) {
    playTrack(currentTrack + 1);
  } else {
    Serial.println("Playlist Ende");
    stop();
  }
}

void AudioHandler::previous() {
  if (currentTrack > 0) {
    playTrack(currentTrack - 1);
  } else {
    playTrack(0);
  }
}

void AudioHandler::loop() {
  if (playing && !paused && !radioMode) {
    if (!copier.copy()) {
      audioFile.close();
      if (currentTrack < trackCount - 1) {
        playTrack(currentTrack + 1);
      } else {
        playing = false;
        Serial.println("Playlist beendet");
      }
    }
  }
}

void AudioHandler::setVolume(float vol) {
  currentVolume = constrain(vol, 0.0, 1.0);
  volume.setVolume(currentVolume);
  Serial.printf("Volume: %.0f%%\n", currentVolume * 100);
}

float AudioHandler::getVolume() {
  return currentVolume;
}

bool AudioHandler::isPlaying() {
  return playing && !paused;
}

bool AudioHandler::isPaused() {
  return paused;
}

int AudioHandler::getCurrentTrack() {
  return currentTrack + 1;
}

int AudioHandler::getTotalTracks() {
  return trackCount;
}

float AudioHandler::getTrackProgress() {
  if (!playing || !audioFile) return 0.0f;
  size_t sz = audioFile.size();
  if (sz == 0) return 0.0f;
  return (float)audioFile.position() / (float)sz;
}

float AudioHandler::getPlaylistProgress() {
  if (trackCount == 0) return 0.0f;
  return ((float)currentTrack + getTrackProgress()) / (float)trackCount;
}

String AudioHandler::getPlaylistName() {
  if (radioMode) return currentTrackName;
  if (currentFolder.length() == 0) return "";
  String p = currentFolder;
  if (p.endsWith("/")) p = p.substring(0, p.length() - 1);
  int slash = p.lastIndexOf('/');
  return (slash >= 0) ? p.substring(slash + 1) : p;
}

String AudioHandler::getTrackName() {
  if (radioMode && radioTitle.length() > 0) return radioTitle;
  return currentTrackName;
}