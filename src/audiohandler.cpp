#include "audiohandler.h"
#include "sdcard.h"
#include "spimanager.h"
#include "config.h"
#include "AudioTools.h"
#include "AudioTools/AudioCodecs/CodecMP3Helix.h"

AudioHandler audio;

// Audio components
static I2SStream i2s;
static VolumeStream volume(i2s);
static MP3DecoderHelix decoder;
static EncodedAudioStream out(&volume, &decoder);
static StreamCopy copier;
static File audioFile;

bool AudioHandler::begin() {
  Serial.print("Audio init... ");

  // Configure I2S output
  auto config = i2s.defaultConfig(TX_MODE);
  config.pin_bck = I2S_BCLK;
  config.pin_ws = I2S_LRC;
  config.pin_data = I2S_DOUT;
  i2s.begin(config);

  // Configure volume
  volume.begin(config);
  volume.setVolume(currentVolume);

  // Start decoder
  out.begin();

  Serial.println("OK");
  return true;
}

bool AudioHandler::play(const char* path) {
  // Stop current playback
<<<<<<< Updated upstream
  if (playing) {
    stop();
  }

  // Open file
=======
  if (state != AUDIO_STOPPED) {
    stop();
  }

  // Open file (keeps SPI_SD selected)
>>>>>>> Stashed changes
  audioFile = sdCard.openFile(path);
  if (!audioFile) {
    return false;
  }

<<<<<<< Updated upstream
  copier.begin(out, audioFile);
  playing = true;
=======
  // Check file extension
  String filename = String(path);
  filename.toLowerCase();
  isWavFile = filename.endsWith(".wav");

  if (isWavFile) {
    copier.begin(outWav, audioFile);
  } else {
    copier.begin(outMp3, audioFile);
  }

  currentFile = path;
  state = AUDIO_PLAYING;
>>>>>>> Stashed changes
  Serial.printf("Spiele: %s\n", path);
  return true;
}

void AudioHandler::closeFile() {
  if (audioFile) {
    audioFile.close();
    spiManager.release();
  }
}

void AudioHandler::stop() {
  closeFile();
  state = AUDIO_STOPPED;
  currentFile = "";
  Serial.println("Wiedergabe gestoppt");
}

void AudioHandler::pause() {
  if (state == AUDIO_PLAYING) {
    state = AUDIO_PAUSED;
    Serial.println("Wiedergabe pausiert");
  }
}

void AudioHandler::resume() {
  if (state == AUDIO_PAUSED) {
    state = AUDIO_PLAYING;
    Serial.println("Wiedergabe fortgesetzt");
  }
}

void AudioHandler::loop() {
  if (state == AUDIO_PLAYING) {
    if (!copier.copy()) {
      closeFile();
      state = AUDIO_STOPPED;
      currentFile = "";
      Serial.println("Wiedergabe beendet");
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
<<<<<<< Updated upstream
  return playing;
=======
  return state == AUDIO_PLAYING;
}

AudioState AudioHandler::getState() {
  return state;
>>>>>>> Stashed changes
}