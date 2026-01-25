#include "audiohandler.h"
#include "sdcard.h"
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
  if (playing) {
    stop();
  }

  // Open file
  audioFile = sdCard.openFile(path);
  if (!audioFile) {
    return false;
  }

  copier.begin(out, audioFile);
  playing = true;
  Serial.printf("Spiele: %s\n", path);
  return true;
}

void AudioHandler::stop() {
  if (audioFile) {
    audioFile.close();
  }
  playing = false;
  Serial.println("Wiedergabe gestoppt");
}

void AudioHandler::loop() {
  if (playing) {
    if (!copier.copy()) {
      audioFile.close();
      playing = false;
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
  return playing;
}