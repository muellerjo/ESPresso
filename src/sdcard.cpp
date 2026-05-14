#include "sdcard.h"
#include "config.h"
#include <SPI.h>

SDCardHandler sdCard;

bool SDCardHandler::begin() {
  Serial.print("SD Card init... ");
  
  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  
  if (!SD.begin(SD_CS, SPI, 4000000)) {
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

bool SDCardHandler::isAudioFile(const char* filename) {
  String name = String(filename);
  name.toLowerCase();
  return name.endsWith(".mp3") || name.endsWith(".wav");
}

int SDCardHandler::getAudioFiles(const char* folder, String* fileList, int maxFiles) {
  if (!initialized) return 0;
  
  File dir = SD.open(folder);
  if (!dir || !dir.isDirectory()) {
    return 0;
  }
  
  int count = 0;
  File file = dir.openNextFile();
  
  while (file && count < maxFiles) {
    if (!file.isDirectory() && isAudioFile(file.name())) {
      // Store full path
      String path = String(folder);
      if (!path.endsWith("/")) path += "/";
      path += file.name();
      fileList[count] = path;
      count++;
    }
    file = dir.openNextFile();
  }
  dir.close();
  
  // Sort alphabetically (simple bubble sort)
  for (int i = 0; i < count - 1; i++) {
    for (int j = 0; j < count - i - 1; j++) {
      if (fileList[j] > fileList[j + 1]) {
        String temp = fileList[j];
        fileList[j] = fileList[j + 1];
        fileList[j + 1] = temp;
      }
    }
  }
  
  return count;
}

int SDCardHandler::listSubdirs(const char* path, String* names, int maxItems) {
  if (!initialized) return 0;
  File dir = SD.open(path);
  if (!dir || !dir.isDirectory()) return 0;

  int count = 0;
  File entry = dir.openNextFile();
  while (entry && count < maxItems) {
    if (entry.isDirectory()) {
      String name = String(entry.name());
      if (!name.startsWith(".")) {
        names[count++] = name;
      }
    }
    entry = dir.openNextFile();
  }
  dir.close();

  // Sort alphabetically
  for (int i = 0; i < count - 1; i++)
    for (int j = 0; j < count - i - 1; j++)
      if (names[j] > names[j+1]) { String t = names[j]; names[j] = names[j+1]; names[j+1] = t; }

  return count;
}

bool SDCardHandler::hasAudioFiles(const char* path) {
  String dummy[1];
  return getAudioFiles(path, dummy, 1) > 0;
}