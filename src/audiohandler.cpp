#include "audiohandler.h"
#include "sdcard.h"
#include "config.h"
#include "AudioTools.h"
#include "AudioTools/AudioCodecs/CodecMP3Helix.h"
#include "AudioTools/AudioCodecs/CodecWAV.h"

AudioHandler audio;

// Audio components
static I2SStream i2s;
static VolumeStream volume(i2s);
static MP3DecoderHelix mp3Decoder;
static WAVDecoder wavDecoder;
static EncodedAudioStream outMp3(&volume, &mp3Decoder);
static EncodedAudioStream outWav(&volume, &wavDecoder);
static StreamCopy copier;
static File audioFile;
static bool isWav = false;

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
  if (playing) {
    stop();
  }

  audioFile = sdCard.openFile(path);
  if (!audioFile) {
    return false;
  }

  // Check file extension
  String filename = String(path);
  filename.toLowerCase();
  isWav = filename.endsWith(".wav");

  if (isWav) {
    copier.begin(outWav, audioFile);
  } else {
    copier.begin(outMp3, audioFile);
  }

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
