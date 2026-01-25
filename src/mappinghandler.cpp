#include "mappinghandler.h"
#include <SD.h>

MappingHandler mapping;

bool MappingHandler::begin() {
  Serial.print("Mapping init... ");
  
  File file = SD.open("/mapping.txt", FILE_READ);
  if (!file) {
    Serial.println("FEHLER - Datei nicht gefunden");
    return false;
  }

  count = 0;
  while (file.available() && count < MAX_MAPPINGS) {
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
      
      cardIDs[count] = cardID;
      paths[count] = path;
      count++;
    }
  }

  file.close();
  Serial.printf("OK (%d Eintraege)\n", count);
  return true;
}

String MappingHandler::getPath(const String& cardID) {
  String id = cardID;
  id.toUpperCase();
  
  for (int i = 0; i < count; i++) {
    if (cardIDs[i] == id) {
      return paths[i];
    }
  }
  return "";
}

void MappingHandler::printAll() {
  Serial.println("=== Mappings ===");
  for (int i = 0; i < count; i++) {
    Serial.printf("  %s -> %s\n", cardIDs[i].c_str(), paths[i].c_str());
  }
}