#ifndef AUDIOHANDLER_H
#define AUDIOHANDLER_H

#include <Arduino.h>
#include <FS.h>

class AudioHandler {
public:
  bool begin();
  bool play(const char* path);
  void stop();
  void loop();
  void setVolume(float vol);  // 0.0 - 1.0
  float getVolume();
  bool isPlaying();

private:
  bool playing = false;
  float currentVolume = 0.6;
};

extern AudioHandler audio;

#endif