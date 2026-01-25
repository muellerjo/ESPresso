#include <Arduino.h>
#include "sdcard.h"
#include "audiohandler.h"
#include "rfidhandler.h"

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

  if (!rfid.begin()) {
    Serial.println("RFID nicht verfuegbar");
  }

  audio.play("/system/mixkit-retro-game-notification-212.wav");
  Serial.println("\nWarte auf RFID Karte...");
}

void loop() {
  audio.loop();
  rfid.loop();  // Checks only every 250ms

  String cardID = rfid.getCardID();
  if (cardID.length() > 0) {
    Serial.printf("Karte: %s\n", cardID.c_str());
    // Later: play mapped file
    // audio.play("/mp3/0001.mp3");
  }
}