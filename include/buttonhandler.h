#ifndef BUTTONHANDLER_H
#define BUTTONHANDLER_H

#include <Arduino.h>

enum ButtonEvent {
  BTN_NONE,
  BTN_PLAY_PAUSE_PRESS,
  BTN_NEXT_PRESS,
  BTN_PREV_PRESS
};

class ButtonHandler {
public:
  bool begin();
  void loop();
  ButtonEvent getEvent();

private:
  ButtonEvent currentEvent = BTN_NONE;
  
  bool lastPlayPause = HIGH;
  bool lastNext = HIGH;
  bool lastPrev = HIGH;
  
  unsigned long lastDebounce = 0;
  const unsigned long DEBOUNCE_MS = 50;
};

extern ButtonHandler buttons;

#endif