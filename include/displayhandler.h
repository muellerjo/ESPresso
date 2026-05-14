#ifndef DISPLAYHANDLER_H
#define DISPLAYHANDLER_H

#include <Arduino.h>

class DisplayHandler {
public:
  bool begin();
  void startTask();         // call after all hardware is ready
  void loop();
  void showText(const char* text);
  void showCard(const char* cardID);
  void drawScreen();        // normal playback screen (core 0 task)
  void drawPairingScreen(); // pairing mode screen   (core 0 task)

private:
  // Cached names for scroll-reset detection (written+read only in display task)
  String lastPlaylistName = "";
  String lastTrackName    = "";

  // Pixel-scroll state for playlist name (row 1)
  int   scrollPL            = 0;
  unsigned long scrollPLTime = 0;
  bool  scrollPLPaused       = false;
  unsigned long scrollPLPauseStart = 0;

  // Pixel-scroll state for track name (row 2)
  int   scrollTR            = 0;
  unsigned long scrollTRTime = 0;
  bool  scrollTRPaused       = false;
  unsigned long scrollTRPauseStart = 0;

  void drawProgressBar(int x, int y, int w, int h, float progress);
  void drawStatusIcon(int x, int y, bool playing, bool paused);
  void tickScroll(int textPx, int areaPx, int &offset,
                  unsigned long &lastTime, bool &paused,
                  unsigned long &pauseStart);
};

extern DisplayHandler display;

#endif
