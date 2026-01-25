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
  if (millis() - lastDebounce < DEBOUNCE_MS) {
    return;
  }
  
  bool playPause = digitalRead(BTN_PLAY_PAUSE);
  bool next = digitalRead(BTN_NEXT);
  bool prev = digitalRead(BTN_PREV);
  
  // Play/Pause pressed (HIGH -> LOW)
  if (lastPlayPause == HIGH && playPause == LOW) {
    currentEvent = BTN_PLAY_PAUSE_PRESS;
    lastDebounce = millis();
  }
  // Next pressed
  else if (lastNext == HIGH && next == LOW) {
    currentEvent = BTN_NEXT_PRESS;
    lastDebounce = millis();
  }
  // Previous pressed
  else if (lastPrev == HIGH && prev == LOW) {
    currentEvent = BTN_PREV_PRESS;
    lastDebounce = millis();
  }
  
  lastPlayPause = playPause;
  lastNext = next;
  lastPrev = prev;
}

ButtonEvent ButtonHandler::getEvent() {
  ButtonEvent evt = currentEvent;
  currentEvent = BTN_NONE;
  return evt;
}