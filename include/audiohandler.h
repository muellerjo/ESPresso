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
  void pause();
  void resume();
  void togglePause();
  void next();
  void previous();
  void loop();
  void setVolume(float vol);
  float getVolume();
  bool isPlaying();
  bool isPaused();
  int getCurrentTrack();
  int getTotalTracks();
  float getTrackProgress();
  float getPlaylistProgress();
  String getPlaylistName();
  String getTrackName();

private:
  bool playing = false;
  bool paused = false;
  float currentVolume = 0.6;
  bool isWavFile = false;
  String currentFolder = "";
  String currentTrackName = "";

  static const int MAX_TRACKS = 100;
  String playlist[MAX_TRACKS];
  int trackCount = 0;
  int currentTrack = 0;

  bool playTrack(int index);
};

extern AudioHandler audio;

#endif