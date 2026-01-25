#ifndef RFIDHANDLER_H
#define RFIDHANDLER_H

#include <Arduino.h>

class RFIDHandler {
public:
  bool begin();
  bool checkCard();  // Returns true if new card detected
  String getCardID();
  void loop();

private:
  String lastCardID = "";
  String currentCardID = "";
  bool newCard = false;
  unsigned long lastCheck = 0;
  const unsigned long CHECK_INTERVAL = 250;  // ms
};

extern RFIDHandler rfid;

#endif