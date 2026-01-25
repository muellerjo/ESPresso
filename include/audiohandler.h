#ifndef AUDIOHANDLER_H
#define AUDIOHANDLER_H

#include <Arduino.h>
#include <FS.h>

enum AudioState {
  AUDIO_STOPPED,
  AUDIO_PLAYING,
  AUDIO_PAUSED
};

class AudioHandler {
public:
  bool begin();
  bool play(const char* path);
  void stop();
  void pause();
  void resume();
  void loop();
  void setVolume(float vol);
  float getVolume();
  bool isPlaying();
  AudioState getState();

private:
  AudioState state = AUDIO_STOPPED;
  float currentVolume = 0.6;
  String currentFile = "";
  bool isWavFile = false;
  void closeFile();
};

extern AudioHandler audio;

#endif