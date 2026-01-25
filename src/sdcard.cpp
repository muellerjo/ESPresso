#include "sdcard.h"
#include "config.h"
#include <SPI.h>

SDCardHandler sdCard;

bool SDCardHandler::begin() {
  Serial.print("SD Card init... ");
  
  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  
  if (!SD.begin(SD_CS,SPI,4000000)) {
    Serial.println("FEHLER - Keine Verbindung");
    initialized = false;
    return false;
  }
  
  if (SD.cardType() == CARD_NONE) {
    Serial.println("FEHLER - Keine Karte");
    initialized = false;
    return false;
  }
  
  Serial.println("OK");
  initialized = true;
  return true;
}

void SDCardHandler::printSizeInfo() {
  if (!initialized) {
    Serial.println("SD Size: FEHLER - Nicht initialisiert");
    return;
  }
  
  uint64_t total = SD.cardSize() / (1024 * 1024);
  uint64_t used = SD.usedBytes() / (1024 * 1024);
  uint64_t free = total - used;
  
  Serial.printf("SD Size: %llu MB total, %llu MB frei\n", total, free);
}

void SDCardHandler::printFilesInfo() {
  if (!initialized) {
    Serial.println("SD Files: FEHLER - Nicht initialisiert");
    return;
  }
  
  int files = 0;
  int dirs = 0;
  countItems("/", files, dirs);
  
  Serial.printf("SD Files: %d Dateien, %d Ordner\n", files, dirs);
}

void SDCardHandler::countItems(const char* path, int& files, int& dirs) {
  File root = SD.open(path);
  
  if (!root || !root.isDirectory()) {
    return;
  }
  
  File file = root.openNextFile();
  
  while (file) {
    if (file.isDirectory()) {
      dirs++;
      String subpath = String(path);
      if (!subpath.endsWith("/")) subpath += "/";
      subpath += file.name();
      countItems(subpath.c_str(), files, dirs);
    } else {
      files++;
    }
    file = root.openNextFile();
  }
  
  root.close();
}

File SDCardHandler::openFile(const char* path) {
  if (!initialized) {
    Serial.println("SD openFile: FEHLER - Nicht initialisiert");
    return File();
  }
  
  File file = SD.open(path);
  if (!file) {
    Serial.printf("SD openFile: FEHLER - %s nicht gefunden\n", path);
  }
  return file;
}