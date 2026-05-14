#include "buttonhandler.h"
#include "config.h"

ButtonHandler buttons;

bool ButtonHandler::begin() {
  Serial.print("Buttons init... ");
  btns[0].pin = BTN_PLAY_PAUSE;
  btns[1].pin = BTN_NEXT;
  btns[2].pin = BTN_PREV;
  for (auto& b : btns) pinMode(b.pin, INPUT_PULLUP);
  Serial.println("OK");
  return true;
}

void ButtonHandler::loop() {
  unsigned long now = millis();

  // ── Per-button debounce ─────────────────────────────────────────────────────
  for (auto& b : btns) {
    bool reading = digitalRead(b.pin);
    if (reading != b.raw) {
      b.raw     = reading;
      b.changed = now;
    }
    // Only accept the new state after it has been stable for DEBOUNCE_MS
    if ((now - b.changed) >= DEBOUNCE_MS && reading != b.stable) {
      bool prev = b.stable;
      b.stable  = reading;
      if (prev == HIGH && reading == LOW) {
        // Falling edge = button pressed
        switch (&b - btns) {
          case 0: currentEvent = BTN_PLAY_PAUSE_PRESS; break;
          case 1: currentEvent = BTN_NEXT_PRESS;        break;
          case 2: currentEvent = BTN_PREV_PRESS;        break;
        }
      }
    }
  }

  // ── NEXT + PREV combo (uses debounced states) ───────────────────────────────
  bool nextHeld = (btns[1].stable == LOW);
  bool prevHeld = (btns[2].stable == LOW);

  if (nextHeld && prevHeld) {
    if (!comboActive) { comboActive = true; comboFired = false; comboStart = now; }
    if (!comboFired && now - comboStart >= COMBO_MS) {
      currentEvent = BTN_PAIRING_ENTER;
      comboFired   = true;
    }
  } else {
    comboActive = false;
    comboFired  = false;
  }
}

ButtonEvent ButtonHandler::getEvent() {
  ButtonEvent evt = currentEvent;
  currentEvent    = BTN_NONE;
  return evt;
}
