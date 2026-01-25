#include <Arduino.h>
#include "sdcard.h"
#include "audiohandler.h"
#include "rfidhandler.h"
#include "mappinghandler.h"

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== MP3 Player ===");

  if (!sdCard.begin()) {
    while(1);
  }
  sdCard.printSizeInfo();
  sdCard.printFilesInfo();

  if (!mapping.begin()) {
    Serial.println("Mapping nicht gefunden - weiter ohne");
  }
  mapping.printAll();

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
  rfid.loop();

  String cardID = rfid.getCardID();
  if (cardID.length() > 0) {
    Serial.printf("Karte: %s\n", cardID.c_str());
    
    String path = mapping.getPath(cardID);
    if (path.length() > 0) {
      String file = path + "/0001.mp3";
      Serial.printf("Spiele: %s\n", file.c_str());
      audio.play(file.c_str());
    } else {
      Serial.println("Unbekannte Karte");
    }
  }
}
