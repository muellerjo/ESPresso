#include <Arduino.h>
#include "config.h"
#include "spimanager.h"
#include "sdcard.h"
#include "audiohandler.h"

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== MP3 Player ===");

  // Init SPI manager first
  spiManager.begin();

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
    while(1);
  }

  // Play startup sound
  audio.play("/system/mixkit-retro-game-notification-212.wav");

  Serial.println("\nWarte auf RFID Karte...");
}

void loop() {
  audio.loop();

  if (rfid.cardPresent()) {
    String cardID = rfid.getCardID();
    Serial.printf("Karte: %s\n", cardID.c_str());

    String path = mapping.getPath(cardID);
    if (path.length() > 0) {
      String file = path + "/0001.mp3";
      audio.play(file.c_str());
    } else {
      Serial.println("Unbekannte Karte - bereit zum Zuweisen");
    }
  }
}