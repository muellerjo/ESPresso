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

bool AudioHandler::begin() {
  Serial.print("Audio init... ");

  auto config = i2s.defaultConfig(TX_MODE);
  config.pin_bck = I2S_BCLK;
  config.pin_ws = I2S_LRC;
  config.pin_data = I2S_DOUT;
  i2s.begin(config);

  volume.begin(config);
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

bool AudioHandler::playTrack(int index) {
  if (index < 0 || index >= trackCount) {
    return false;
  }
  
  if (audioFile) {
    audioFile.close();
  }
  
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

  if (isWavFile) {
    copier.begin(outWav, audioFile);
  } else {
    copier.begin(outMp3, audioFile);
  }

  playing = true;
  paused = false;
  Serial.printf("Spiele [%d/%d]: %s\n", currentTrack + 1, trackCount, path);
  return true;
}

void AudioHandler::stop() {
  if (audioFile) {
    audioFile.close();
  }
  playing = false;
  paused = false;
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
  if (playing && !paused) {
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
  if (currentFolder.length() == 0) return "";
  String p = currentFolder;
  if (p.endsWith("/")) p = p.substring(0, p.length() - 1);
  int slash = p.lastIndexOf('/');
  return (slash >= 0) ? p.substring(slash + 1) : p;
}

String AudioHandler::getTrackName() {
  return currentTrackName;
}