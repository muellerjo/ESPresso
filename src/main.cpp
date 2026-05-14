#include <Arduino.h>
#include "sdcard.h"
#include "audiohandler.h"
#include "rfidhandler.h"
#include "mappinghandler.h"
#include "buttonhandler.h"
#include "displayhandler.h"
#include "pairinghandler.h"
#include "wifihandler.h"
#include "radiohandler.h"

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
  radio.loop();
  rfid.loop();
  buttons.loop();
  display.loop();
  pairing.loop();

  ButtonEvent evt = buttons.getEvent();

  if (evt != BTN_NONE) display.notifyActivity();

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
    display.notifyActivity();
    String path = mapping.getPath(cardID);
    if (path.length() > 0) {
      if (path.startsWith("http")) {
        radio.play(path.c_str());
      } else {
        // Only disconnect WiFi if stream was established (not mid-connect):
        // force-killing the connect task can leave a pending lwIP DNS callback,
        // and WiFi.mode(WIFI_OFF) deadlocks in that state.
        bool wasStreaming = radio.isActive() && !radio.isConnecting();
        radio.stop();           // tears down ICYStream, radio task, and any in-progress connect
        if (wasStreaming) wifiConn.disconnect();
        audio.playFolder(path.c_str());
      }
    } else {
      // No path assigned — save ID first (so it's in the file even if pairing is cancelled)
      if (!mapping.isKnown(cardID)) {
        mapping.addMapping(cardID, "");
        Serial.printf("Neue Karte gespeichert: %s\n", cardID.c_str());
      }
      pairing.enterWithCard(cardID);  // ask parent to assign a folder
    }
  }
}