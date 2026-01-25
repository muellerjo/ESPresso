#ifndef SDCARD_H
#define SDCARD_H

#include <Arduino.h>
#include <FS.h>
#include <SD.h>

class SDCardHandler {
public:
  bool begin();
  void printSizeInfo();
  void printFilesInfo();
  File openFile(const char* path);
  bool isInitialized() { return initialized; }
  
private:
  bool initialized = false;
  void countItems(const char* path, int& files, int& dirs);
};

extern SDCardHandler sdCard;

#endif