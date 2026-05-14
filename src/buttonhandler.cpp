#include "buttonhandler.h"
#include "config.h"

ButtonHandler buttons;

// ── Interrupt flags (set in ISR, cleared in loop) ─────────────────────────────
static volatile bool g_fired[3] = {false, false, false};

static void IRAM_ATTR isrBtn0() { g_fired[0] = true; }
static void IRAM_ATTR isrBtn1() { g_fired[1] = true; }
static void IRAM_ATTR isrBtn2() { g_fired[2] = true; }

bool ButtonHandler::begin() {
  Serial.print("Buttons init... ");
  btns[0].pin = BTN_PLAY_PAUSE;
  btns[1].pin = BTN_NEXT;
  btns[2].pin = BTN_PREV;

  for (auto& b : btns) pinMode(b.pin, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(btns[0].pin), isrBtn0, FALLING);
  attachInterrupt(digitalPinToInterrupt(btns[1].pin), isrBtn1, FALLING);
  attachInterrupt(digitalPinToInterrupt(btns[2].pin), isrBtn2, FALLING);

  Serial.println("OK");
  return true;
}

void ButtonHandler::loop() {
  unsigned long now = millis();

  // ── Per-button deferred debounce ──────────────────────────────────────────────
  // ISR sets g_fired when a falling edge occurs. We start a debounce timer then,
  // and only emit an event once the pin has actually been LOW for DEBOUNCE_MS
  // (filters bounce) and HOLDOFF_MS has passed since the last event.
  for (int i = 0; i < 3; i++) {
    if (g_fired[i]) {
      g_fired[i] = false;
      // Only start timer if no debounce already running for this button
      if (btns[i].debounceStart == 0) {
        btns[i].debounceStart = now;
      }
    }

    if (btns[i].debounceStart != 0) {
      if (now - btns[i].debounceStart >= DEBOUNCE_MS) {
        // Pin must still be LOW (actual press, not a spike)
        if (digitalRead(btns[i].pin) == LOW) {
          if (now - btns[i].lastFired >= HOLDOFF_MS) {
            btns[i].lastFired = now;
            switch (i) {
              case 0: currentEvent = BTN_PLAY_PAUSE_PRESS; break;
              case 1: currentEvent = BTN_NEXT_PRESS;        break;
              case 2: currentEvent = BTN_PREV_PRESS;        break;
            }
          }
        }
        btns[i].debounceStart = 0;
      }
    }
  }

  // ── NEXT + PREV combo (5 s hold) ─────────────────────────────────────────────
  // Uses direct digitalRead — timing is not critical for this hidden-gem trigger.
  bool nextHeld = (digitalRead(btns[1].pin) == LOW);
  bool prevHeld = (digitalRead(btns[2].pin) == LOW);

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
