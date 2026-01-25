#include <Arduino.h>
#include "sdcard.h"
#include "audiohandler.h"
#include "rfidhandler.h"
#include "mappinghandler.h"
#include "buttonhandler.h"

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== MP3 Player ===");

  if (!sdCard.begin()) {
    while(1);
  }
  sdCard.printSizeInfo();

  if (!mapping.begin()) {
    Serial.println("Mapping nicht gefunden");
  }

  if (!audio.begin()) {
    while(1);
  }
  audio.setVolume(0.6);

  if (!rfid.begin()) {
    Serial.println("RFID nicht verfuegbar");
  }

  buttons.begin();

  audio.play("/system/mixkit-retro-game-notification-212.wav");
  Serial.println("\nBereit!");
}

void loop() {
  audio.loop();
  rfid.loop();
  buttons.loop();

  // Button events
  ButtonEvent evt = buttons.getEvent();
  switch (evt) {
    case BTN_PLAY_PAUSE_PRESS:
      Serial.println("Button: Play/Pause");
      audio.togglePause();
      break;
    case BTN_NEXT_PRESS:
      Serial.println("Button: Next");
      audio.next();
      break;
    case BTN_PREV_PRESS:
      Serial.println("Button: Previous");
      audio.previous();
      break;
    default:
      break;
  }

  // RFID
  String cardID = rfid.getCardID();
  if (cardID.length() > 0) {
    Serial.printf("Karte: %s\n", cardID.c_str());
    
    String path = mapping.getPath(cardID);
    if (path.length() > 0) {
      audio.playFolder(path.c_str());
    } else {
      Serial.println("Unbekannte Karte");
    }
  }
}
