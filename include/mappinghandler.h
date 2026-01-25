#ifndef MAPPINGHANDLER_H
#define MAPPINGHANDLER_H

#include <Arduino.h>

class MappingHandler {
public:
  bool begin();
  String getPath(const String& cardID);
  void printAll();

private:
  static const int MAX_MAPPINGS = 50;
  String cardIDs[MAX_MAPPINGS];
  String paths[MAX_MAPPINGS];
  int count = 0;
};

extern MappingHandler mapping;

#endif