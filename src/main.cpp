#include <Arduino.h>
#include "sdcard.h"
#include "audiohandler.h"
#include "rfidhandler.h"
#include "mappinghandler.h"
#include "displayhandler.h"

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== MP3 Player ===");

  display.begin();
  display.showStartup();

  if (!sdCard.begin()) {
    display.showMessage("SD Karte", "FEHLER!");
    while(1);
  }
  sdCard.printSizeInfo();
  sdCard.printFilesInfo();

  if (!mapping.begin()) {
    Serial.println("Mapping nicht gefunden");
  }
  mapping.printAll();

  if (!audio.begin()) {
    display.showMessage("Audio", "FEHLER!");
    while(1);
  }
  audio.setVolume(0.6);

  if (!rfid.begin()) {
    Serial.println("RFID nicht verfuegbar");
  }

  audio.play("/system/mixkit-retro-game-notification-212.wav");
  display.showWaiting();
  
  Serial.println("\nBereit!");
}

void loop() {
  audio.loop();
  rfid.loop();
  display.loop();

  String cardID = rfid.getCardID();
  if (cardID.length() > 0) {
    Serial.printf("Karte: %s\n", cardID.c_str());
    display.showCard(cardID.c_str());
    delay(500);
    
    String path = mapping.getPath(cardID);
    if (path.length() > 0) {
      audio.playFolder(path.c_str());
      display.showPlaying(path.c_str(), audio.getCurrentTrack(), audio.getTotalTracks());
    } else {
      display.showMessage("Unbekannte", "Karte");
    }
  }
  
  // Update display when track changes
  if (audio.isPlaying()) {
    static int lastTrack = 0;
    if (audio.getCurrentTrack() != lastTrack) {
      lastTrack = audio.getCurrentTrack();
      display.showPlaying("Playing", lastTrack, audio.getTotalTracks());
    }
  }
}