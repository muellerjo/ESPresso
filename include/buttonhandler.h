#ifndef BUTTONHANDLER_H
#define BUTTONHANDLER_H

#include <Arduino.h>

enum ButtonEvent {
  BTN_NONE,
  BTN_PLAY_PAUSE_PRESS,
  BTN_NEXT_PRESS,
  BTN_PREV_PRESS,
  BTN_PAIRING_ENTER   // NEXT + PREV held together for 5 s (hidden gem)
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

  unsigned long lastDebounce   = 0;
  const unsigned long DEBOUNCE_MS = 50;

  // NEXT+PREV combo tracking
  bool          comboActive  = false;
  bool          comboFired   = false;
  unsigned long comboStart   = 0;
  const unsigned long COMBO_MS = 5000;
};

extern ButtonHandler buttons;

#endif