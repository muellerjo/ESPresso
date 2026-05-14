#ifndef RADIOHANDLER_H
#define RADIOHANDLER_H

#include <Arduino.h>

class RadioHandler {
public:
  bool        begin();                        // allocate SSL heap reservation at startup
  bool        play(const char* urlWithName);  // "https://...|Station Name"
  void        stop();
  void        loop(); // call from main loop — starts playback when async connect finishes
  bool        isActive()        const { return active; }
  bool        isConnecting()    const;
  const char* getConnectingName() const;

private:
  bool active = false;
};

extern RadioHandler radio;

#endif
