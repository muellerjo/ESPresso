#include <Arduino.h>
#include "sdcard.h"
#include "audiohandler.h"
#include "rfidhandler.h"
#include "mappinghandler.h"
#include "buttonhandler.h"
#include "displayhandler.h"
#include "pairinghandler.h"

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== MP3 Player ===");

  display.begin();

  if (!sdCard.begin()) { display.showText("SD Fehler!"); while(1); }
  if (!mapping.begin()) Serial.println("Kein Mapping");
  if (!audio.begin())  { display.showText("Audio Fehler!"); while(1); }
  if (!rfid.begin()) Serial.println("Kein RFID");
  buttons.begin();

  display.startTask();  // start after all hw ready — avoids stale screen on init failure

  audio.setVolume(0.6);
  audio.play("/system/mixkit-retro-game-notification-212.wav");
}

void loop() {
  audio.loop();
  rfid.loop();
  buttons.loop();
  display.loop();
  pairing.loop();

  ButtonEvent evt = buttons.getEvent();

  // Hidden gem: NEXT + PREV held 5 s → enter pairing mode
  if (evt == BTN_PAIRING_ENTER && !pairing.isActive()) {
    pairing.enterWaitCard();
    return;
  }

  // Route button events to pairing when active
  if (pairing.isActive()) {
    pairing.handleEvent(evt);
    // Also route new card reads while waiting for a card to pair
    String cardID = rfid.getCardID();
    if (cardID.length() > 0 && pairing.isWaitingCard()) {
      pairing.setCard(cardID);
    }
    return;
  }

  // Normal playback
  switch (evt) {
    case BTN_PLAY_PAUSE_PRESS: audio.togglePause(); break;
    case BTN_NEXT_PRESS:       audio.next(); break;
    case BTN_PREV_PRESS:       audio.previous(); break;
    default: break;
  }

  String cardID = rfid.getCardID();
  if (cardID.length() > 0) {
    String path = mapping.getPath(cardID);
    if (path.length() > 0) {
      audio.playFolder(path.c_str());
    } else {
      pairing.enterWithCard(cardID);  // unknown card → ask parent
    }
  }
}