#ifndef DISPLAYHANDLER_H
#define DISPLAYHANDLER_H

#include <Arduino.h>

class DisplayHandler {
public:
  bool begin();
  void loop();
  void showStartup();
  void showPlaying(const char* title, int track, int total);
  void showVolume(int percent);
  void showCard(const char* cardID);
  void showMessage(const char* line1, const char* line2 = "");
  void showWaiting();

private:
  unsigned long lastUpdate = 0;
  const unsigned long UPDATE_INTERVAL = 250;
  bool needsUpdate = true;
};

extern DisplayHandler display;

#endif