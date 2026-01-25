#ifndef DISPLAYHANDLER_H
#define DISPLAYHANDLER_H

#include <Arduino.h>

class DisplayHandler {
public:
  bool begin();
  void loop();
  void showText(const char* text);
  void showCard(const char* cardID);

private:
  unsigned long lastUpdate = 0;
  int lastTrack = -1;
  bool lastPlaying = false;
  bool lastPaused = false;
};

extern DisplayHandler display;

#endif