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
  
  int getAudioFiles(const char* folder, String* fileList, int maxFiles);
  int listSubdirs(const char* path, String* names, int maxItems);
  bool hasAudioFiles(const char* path);

private:
  bool initialized = false;
  void countItems(const char* path, int& files, int& dirs);
  bool isAudioFile(const char* filename);
};

extern SDCardHandler sdCard;

#endif