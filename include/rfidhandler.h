#ifndef RFIDHANDLER_H
#define RFIDHANDLER_H

#include <Arduino.h>

class RFIDHandler {
public:
  bool begin();
  bool cardPresent();
  String getCardID();
  void loop();

private:
  String lastCardID = "";
};

extern RFIDHandler rfid;

#endif