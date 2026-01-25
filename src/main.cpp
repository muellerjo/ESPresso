#include <Arduino.h>
#include "AudioTools.h"
#include "AudioTools/AudioCodecs/CodecMP3Helix.h"
#include "sdcard.h"
#include "config.h"

// Audio components
I2SStream i2s;
VolumeStream volume(i2s);
MP3DecoderHelix decoder;
EncodedAudioStream out(&volume, &decoder);
StreamCopy copier;

File audioFile;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== MP3 Player Test ===");

  // Init SD card
  if (!sdCard.begin()) {
    while(1);
  }
  sdCard.printSizeInfo();
  sdCard.printFilesInfo();

  // Configure I2S output
  auto config = i2s.defaultConfig(TX_MODE);
  config.pin_bck = I2S_BCLK;
  config.pin_ws = I2S_LRC;
  config.pin_data = I2S_DOUT;
  i2s.begin(config);

  // Configure volume at 60%
  volume.begin(config);
  volume.setVolume(0.6);

  // Start decoder
  out.begin();

  // Open MP3 file
  audioFile = sdCard.openFile("/mp3/0001.mp3");
  if (!audioFile) {
    while(1);
  }
  Serial.println("Spiele: mp3/0001.mp3");
  copier.begin(out, audioFile);
}

void loop() {
  if (!copier.copy()) {
    Serial.println("Wiedergabe beendet");
    audioFile.close();
    while(1);
  }
}