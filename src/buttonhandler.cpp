#include "buttonhandler.h"
#include "config.h"

ButtonHandler buttons;

bool ButtonHandler::begin() {
  Serial.print("Buttons init... ");
  
  pinMode(BTN_PLAY_PAUSE, INPUT_PULLUP);
  pinMode(BTN_NEXT, INPUT_PULLUP);
  pinMode(BTN_PREV, INPUT_PULLUP);
  
  Serial.println("OK");
  return true;
}

void ButtonHandler::loop() {
  unsigned long now = millis();

  bool playPause = digitalRead(BTN_PLAY_PAUSE);
  bool next      = digitalRead(BTN_NEXT);
  bool prev      = digitalRead(BTN_PREV);

  // Hidden-gem combo: NEXT + PREV held simultaneously for COMBO_MS
  if (next == LOW && prev == LOW) {
    if (!comboActive) { comboActive = true; comboFired = false; comboStart = now; }
    if (!comboFired && now - comboStart >= COMBO_MS) {
      currentEvent = BTN_PAIRING_ENTER;
      comboFired = true;
    }
  } else {
    comboActive = false;
    comboFired  = false;
  }

  // Individual presses (only when both aren't held together)
  if (now - lastDebounce >= DEBOUNCE_MS && !(next == LOW && prev == LOW)) {
    if (lastPlayPause == HIGH && playPause == LOW) {
      currentEvent = BTN_PLAY_PAUSE_PRESS;
      lastDebounce = now;
    } else if (lastNext == HIGH && next == LOW) {
      currentEvent = BTN_NEXT_PRESS;
      lastDebounce = now;
    } else if (lastPrev == HIGH && prev == LOW) {
      currentEvent = BTN_PREV_PRESS;
      lastDebounce = now;
    }
  }

  lastPlayPause = playPause;
  lastNext      = next;
  lastPrev      = prev;
}

ButtonEvent ButtonHandler::getEvent() {
  ButtonEvent evt = currentEvent;
  currentEvent = BTN_NONE;
  return evt;
}