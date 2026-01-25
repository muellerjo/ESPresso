#ifndef SPIMANAGER_H
#define SPIMANAGER_H

#include <Arduino.h>

enum SPIDevice {
  SPI_NONE,
  SPI_SD,
  SPI_RFID
};

class SPIManager {
public:
  void begin();
  void select(SPIDevice device);
  void release();
  
private:
  SPIDevice currentDevice = SPI_NONE;
};

extern SPIManager spiManager;

#endif