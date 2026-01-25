#include <Arduino.h>
#include "sdcard.h"
#include "audiohandler.h"
#include "rfidhandler.h"
#include "mappinghandler.h"
#include "buttonhandler.h"
#include "displayhandler.h"

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== MP3 Player ===");

  display.begin();

  if (!sdCard.begin()) while(1);
  if (!mapping.begin()) Serial.println("Kein Mapping");
  if (!audio.begin()) while(1);
  if (!rfid.begin()) Serial.println("Kein RFID");
  buttons.begin();

  audio.setVolume(0.6);
  audio.play("/system/mixkit-retro-game-notification-212.wav");
}

void loop() {
  audio.loop();
  rfid.loop();
  buttons.loop();
  display.loop();

  switch (buttons.getEvent()) {
    case BTN_PLAY_PAUSE_PRESS: audio.togglePause(); break;
    case BTN_NEXT_PRESS:       audio.next(); break;
    case BTN_PREV_PRESS:       audio.previous(); break;
    default: break;
  }

  String cardID = rfid.getCardID();
  if (cardID.length() > 0) {
    display.showCard(cardID.c_str());
    String path = mapping.getPath(cardID);
    if (path.length() > 0) {
      audio.playFolder(path.c_str());
    }
  }
}