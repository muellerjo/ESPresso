#ifndef AUDIOHANDLER_H
#define AUDIOHANDLER_H

#include <Arduino.h>
#include <FS.h>

class AudioHandler {
public:
  bool begin();
  bool play(const char* path);
  bool playFolder(const char* folder);
  void stop();
  void next();
  void previous();
  void loop();
  void setVolume(float vol);
  float getVolume();
  bool isPlaying();
  int getCurrentTrack();
  int getTotalTracks();

private:
  bool playing = false;
  float currentVolume = 0.6;
  bool isWavFile = false;
  
  // Playlist
  static const int MAX_TRACKS = 100;
  String playlist[MAX_TRACKS];
  int trackCount = 0;
  int currentTrack = 0;
  
  bool playTrack(int index);
};

extern AudioHandler audio;

#endif