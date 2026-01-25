#ifndef MAPPINGHANDLER_H
#define MAPPINGHANDLER_H

#include <Arduino.h>
#include <map>

class MappingHandler {
public:
  bool begin();
  bool load();
  bool save();
  String getPath(const String& cardID);
  bool addMapping(const String& cardID, const String& path);
  bool removeMapping(const String& cardID);
  void printAll();
  int count();

private:
  std::map<String, String> mappings;
  const char* filename = "/mapping.txt";
};

extern MappingHandler mapping;

#endif