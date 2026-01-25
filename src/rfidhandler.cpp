#include "rfidhandler.h"
#include "config.h"
#include <SPI.h>
#include <MFRC522.h>

RFIDHandler rfid;

// RFID on HSPI
static SPIClass hspi(HSPI);
static MFRC522 mfrc522(RFID_CS, RFID_RST);

bool RFIDHandler::begin() {
  Serial.print("RFID init... ");

  hspi.begin(RFID_SCK, RFID_MISO, RFID_MOSI, RFID_CS);
  mfrc522.PCD_Init(RFID_CS, RFID_RST);
  
  delay(100);
  
  // Check if reader responds
  byte version = mfrc522.PCD_ReadRegister(MFRC522::VersionReg);
  if (version == 0x00 || version == 0xFF) {
    Serial.println("FEHLER - Keine Verbindung");
    return false;
  }

  Serial.printf("OK (v%d.0)\n", version & 0x0F);
  return true;
}

bool RFIDHandler::cardPresent() {
  return mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial();
}

String RFIDHandler::getCardID() {
  String id = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) {
      id += "0";
    }
    id += String(mfrc522.uid.uidByte[i], HEX);
  }
  id.toUpperCase();
  mfrc522.PICC_HaltA();
  return id;
}

void RFIDHandler::loop() {
  // Can add card removal detection here later
}