#include "rfidhandler.h"
#include "config.h"
#include <SPI.h>
#include <MFRC522.h>

RFIDHandler rfid;

static MFRC522 mfrc522(RFID_CS, RFID_RST);

bool RFIDHandler::begin() {
  Serial.print("RFID init... ");

  pinMode(RFID_CS, OUTPUT);
  digitalWrite(RFID_CS, HIGH);
  
  mfrc522.PCD_Init();
  
  delay(100);
  
  byte version = mfrc522.PCD_ReadRegister(MFRC522::VersionReg);
  Serial.printf("Version: 0x%02X\n", version);
  
  if (version == 0x00 || version == 0xFF) {
    Serial.println("FEHLER - Keine Verbindung");
    return false;
  }

  // Deselect RFID after init - critical!
  digitalWrite(RFID_CS, HIGH);
  
  Serial.printf("OK (v%d.0)\n", version & 0x0F);
  return true;
}

bool RFIDHandler::cardPresent() {
  digitalWrite(RFID_CS, LOW);
  bool result = mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial();
  digitalWrite(RFID_CS, HIGH);  // Deselect after check
  return result;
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
  digitalWrite(RFID_CS, HIGH);  // Deselect after read
  return id;
}

void RFIDHandler::loop() {
}