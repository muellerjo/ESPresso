#include "spimanager.h"
#include "config.h"
#include <SPI.h>

SPIManager spiManager;

void SPIManager::begin() {
  // Configure all CS pins as outputs, HIGH (deselected)
  pinMode(SD_CS, OUTPUT);
  pinMode(RFID_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);
  digitalWrite(RFID_CS, HIGH);
  
  // Init SPI bus once
  SPI.begin(SD_SCK, SD_MISO, SD_MOSI);
  
  currentDevice = SPI_NONE;
}

void SPIManager::select(SPIDevice device) {
  if (currentDevice == device) {
    return;
  }
  
  // Deselect all first
  digitalWrite(SD_CS, HIGH);
  digitalWrite(RFID_CS, HIGH);
  
  delay(SPI_SWITCH_DELAY);
  
  // Select requested device
  switch (device) {
    case SPI_SD:
      digitalWrite(RFID_CS, HIGH);
      digitalWrite(SD_CS, LOW);
      break;
    case SPI_RFID:
      digitalWrite(SD_CS, HIGH);
      digitalWrite(RFID_CS, LOW);
      break;
    case SPI_NONE:
    default:
      break;
  }
  
  currentDevice = device;
}

void SPIManager::release() {
  digitalWrite(SD_CS, HIGH);
  digitalWrite(RFID_CS, HIGH);
  currentDevice = SPI_NONE;
}