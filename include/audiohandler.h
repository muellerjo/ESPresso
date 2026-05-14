#ifndef AUDIOHANDLER_H
#define AUDIOHANDLER_H

#include <Arduino.h>
#include <FS.h>

class AudioHandler {
public:
  bool begin();
  bool play(const char* path);
  bool playFolder(const char* folder);
  void beginRadioStream(Stream& src, const String& stationName);
  void setRadioMode(bool r);
  void setRadioTitle(const String& title);
  void stop();
  void freeDecoderHeap();  // frees MP3 decoder heap — call before WiFi/SSL connect
  bool checkStreamDrop();  // returns true (once) when radio stream starved for >5 s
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
  bool isRadioMode() const { return radioMode; }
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
  bool radioMode = false;
  String radioTitle = "";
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
