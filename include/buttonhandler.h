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
  static const unsigned long DEBOUNCE_MS = 30;   // stable time before accepting press
  static const unsigned long HOLDOFF_MS  = 250;  // minimum time between two events on same btn
  static const unsigned long COMBO_MS    = 5000; // NEXT+PREV hold time for pairing mode

  ButtonEvent currentEvent = BTN_NONE;

  struct Btn {
    int           pin;
    unsigned long debounceStart = 0; // when ISR first fired for current press
    unsigned long lastFired     = 0; // when we last emitted an event for this btn
  } btns[3]; // 0=play/pause  1=next  2=prev

  // Combo state (uses digitalRead, not ISR — 5 s hold, timing is not critical)
  bool          comboActive = false;
  bool          comboFired  = false;
  unsigned long comboStart  = 0;
};

extern ButtonHandler buttons;

#endif
