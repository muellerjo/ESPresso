#include "rfidhandler.h"
#include "config.h"
#include <SPI.h>
#include <MFRC522.h>

extern SPIClass HSPIRFID;

RFIDHandler rfid;

static MFRC522 mfrc522(RFID_CS, RFID_RST);

bool RFIDHandler::begin() {
  Serial.print("RFID init... ");

  HSPIRFID.begin(RFID_SCK, RFID_MISO, RFID_MOSI, RFID_CS);
  
  mfrc522.PCD_Init();
  delay(100);
  
  byte version = mfrc522.PCD_ReadRegister(MFRC522::VersionReg);
  
  Serial.printf("Version: 0x%02X\n", version);
  
  if (version == 0x00 || version == 0xFF) {
    Serial.println("FEHLER - Keine Verbindung");
    return false;
  }

  Serial.printf("OK (v%d.0)\n", version & 0x0F);
  return true;
}

bool RFIDHandler::checkCard() {
  if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
    currentCardID = "";
    for (byte i = 0; i < mfrc522.uid.size; i++) {
      if (mfrc522.uid.uidByte[i] < 0x10) {
        currentCardID += "0";
      }
      currentCardID += String(mfrc522.uid.uidByte[i], HEX);
    }
    currentCardID.toUpperCase();
    mfrc522.PICC_HaltA();
    
    if (currentCardID != lastCardID) {
      lastCardID = currentCardID;
      newCard = true;
      return true;
    }
  } else {
    // No card present - reset lastCardID so same card can be detected again
    lastCardID = "";
  }
  return false;
}

String RFIDHandler::getCardID() {
  if (newCard) {
    newCard = false;
    return currentCardID;
  }
  return "";  // Return empty if no new card
}

void RFIDHandler::loop() {
  unsigned long now = millis();
  if (now - lastCheck >= CHECK_INTERVAL) {
    lastCheck = now;

    // Watchdog: SPI returns 0x00 or 0xFF when MFRC522 is stuck — re-init and skip this cycle
    byte v = mfrc522.PCD_ReadRegister(MFRC522::VersionReg);
    if (v == 0x00 || v == 0xFF) {
      Serial.println("RFID: SPI fault, re-init");
      mfrc522.PCD_Init();
      return;
    }

    checkCard();
  }
}