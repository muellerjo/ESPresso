#include "mappinghandler.h"
#include "sdcard.h"
#include <SD.h>

MappingHandler mapping;

bool MappingHandler::begin() {
  Serial.print("Mapping init... ");
  if (!load()) {
    Serial.println("FEHLER - Datei nicht gefunden");
    return false;
  }
  Serial.printf("OK (%d Eintraege)\n", count());
  return true;
}

bool MappingHandler::load() {
  mappings.clear();

  File file = SD.open(filename, FILE_READ);
  if (!file) {
    return false;
  }

  while (file.available()) {
    String line = file.readStringUntil('\n');
    line.trim();
    
    // Skip empty lines and comments
    if (line.length() == 0 || line.startsWith("#")) {
      continue;
    }

    int separator = line.indexOf('=');
    if (separator > 0) {
      String cardID = line.substring(0, separator);
      String path = line.substring(separator + 1);
      cardID.trim();
      path.trim();
      cardID.toUpperCase();
      mappings[cardID] = path;
    }
  }

  file.close();
  return true;
}

bool MappingHandler::save() {
  File file = SD.open(filename, FILE_WRITE);
  if (!file) {
    Serial.println("Mapping save: FEHLER");
    return false;
  }

  file.println("# RFID Mapping");
  file.println("# Format: CARDID=/pfad/zum/ordner");
  file.println();

  for (auto const& entry : mappings) {
    file.printf("%s=%s\n", entry.first.c_str(), entry.second.c_str());
  }

  file.close();
  Serial.println("Mapping gespeichert");
  return true;
}

String MappingHandler::getPath(const String& cardID) {
  String id = cardID;
  id.toUpperCase();
  
  if (mappings.find(id) != mappings.end()) {
    return mappings[id];
  }
  return "";
}

bool MappingHandler::addMapping(const String& cardID, const String& path) {
  String id = cardID;
  id.toUpperCase();
  mappings[id] = path;
  return save();
}

bool MappingHandler::removeMapping(const String& cardID) {
  String id = cardID;
  id.toUpperCase();
  
  if (mappings.find(id) != mappings.end()) {
    mappings.erase(id);
    return save();
  }
  return false;
}

void MappingHandler::printAll() {
  Serial.println("=== Mappings ===");
  for (auto const& entry : mappings) {
    Serial.printf("  %s -> %s\n", entry.first.c_str(), entry.second.c_str());
  }
  Serial.printf("Total: %d\n", count());
}

int MappingHandler::count() {
  return mappings.size();
}