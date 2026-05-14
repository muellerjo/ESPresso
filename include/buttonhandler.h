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
  static const unsigned long DEBOUNCE_MS = 30;
  static const unsigned long COMBO_MS    = 5000;

  ButtonEvent currentEvent = BTN_NONE;

  // Per-button debounce state
  struct Btn {
    int  pin;
    bool raw     = HIGH;  // last raw reading
    bool stable  = HIGH;  // debounced state
    unsigned long changed = 0;  // time of last raw change
  } btns[3];  // 0=play/pause, 1=next, 2=prev

  // NEXT+PREV combo tracking (uses debounced states)
  bool          comboActive = false;
  bool          comboFired  = false;
  unsigned long comboStart  = 0;
};

extern ButtonHandler buttons;

#endif
