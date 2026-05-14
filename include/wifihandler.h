#ifndef WIFIHANDLER_H
#define WIFIHANDLER_H

#include <Arduino.h>

class WiFiHandler {
public:
  bool connect();       // reads /wifi.txt from SD, connects; returns false on failure
  void disconnect();
  bool isConnected() const;
  bool isActive() const;    // true while WiFi mode is enabled
  int  getRSSIBars() const; // -1=inactive, 0=no signal, 1-3=signal strength

private:
  bool active = false;
  static const unsigned long CONNECT_TIMEOUT_MS = 10000;
};

extern WiFiHandler wifiConn;

#endif
