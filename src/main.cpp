#include <Arduino.h>
#include "sdcard.h"
#include "audiohandler.h"

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== MP3 Player ===");

  if (!sdCard.begin()) {
    while(1);
  }
  sdCard.printSizeInfo();
  sdCard.printFilesInfo();

  if (!audio.begin()) {
    while(1);
  }

  audio.setVolume(0.6);
  audio.play("/system/mixkit-retro-game-notification-212.wav");
}

void loop() {
  audio.loop();
}