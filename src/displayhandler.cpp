#include "displayhandler.h"
#include "config.h"
#include <U8g2lib.h>
#include <Wire.h>

DisplayHandler display;

// SH1106 128x64 I2C
static U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

bool DisplayHandler::begin() {
  Serial.print("Display init... ");
  
  Wire.begin(DISPLAY_SDA, DISPLAY_SCL);
  
  if (!u8g2.begin()) {
    Serial.println("FEHLER");
    return false;
  }
  
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.setContrast(255);
  
  Serial.println("OK");
  showStartup();
  return true;
}

void DisplayHandler::loop() {
  // Update throttling
  if (!needsUpdate) return;
  if (millis() - lastUpdate < UPDATE_INTERVAL) return;
  
  lastUpdate = millis();
  needsUpdate = false;
}

void DisplayHandler::showStartup() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB14_tr);
  u8g2.drawStr(20, 30, "TonUINO");
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(30, 50, "Starting...");
  u8g2.sendBuffer();
}

void DisplayHandler::showPlaying(const char* title, int track, int total) {
  u8g2.clearBuffer();
  
  // Title bar
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 10, "Spielt:");
  
  // Track name (truncate if too long)
  u8g2.setFont(u8g2_font_7x13B_tf);
  String name = String(title);
  if (name.length() > 18) {
    name = name.substring(0, 15) + "...";
  }
  u8g2.drawStr(0, 30, name.c_str());
  
  // Track counter
  u8g2.setFont(u8g2_font_6x10_tf);
  char trackInfo[20];
  sprintf(trackInfo, "Track %d / %d", track, total);
  u8g2.drawStr(0, 50, trackInfo);
  
  // Progress bar frame
  u8g2.drawFrame(0, 54, 128, 10);
  
  // Progress bar fill
  if (total > 0) {
    int width = (track * 126) / total;
    u8g2.drawBox(1, 55, width, 8);
  }
  
  u8g2.sendBuffer();
  needsUpdate = true;
}

void DisplayHandler::showVolume(int percent) {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB14_tr);
  u8g2.drawStr(10, 25, "Volume");
  
  char vol[10];
  sprintf(vol, "%d%%", percent);
  u8g2.drawStr(50, 50, vol);
  
  // Volume bar
  u8g2.drawFrame(10, 54, 108, 8);
  u8g2.drawBox(11, 55, (percent * 106) / 100, 6);
  
  u8g2.sendBuffer();
}

void DisplayHandler::showCard(const char* cardID) {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 10, "Karte erkannt:");
  u8g2.setFont(u8g2_font_7x13B_tf);
  u8g2.drawStr(0, 35, cardID);
  u8g2.sendBuffer();
}

void DisplayHandler::showMessage(const char* line1, const char* line2) {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_7x13B_tf);
  u8g2.drawStr(0, 25, line1);
  if (strlen(line2) > 0) {
    u8g2.drawStr(0, 45, line2);
  }
  u8g2.sendBuffer();
}

void DisplayHandler::showWaiting() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB14_tr);
  u8g2.drawStr(5, 25, "TonUINO");
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 50, "Warte auf Karte...");
  u8g2.sendBuffer();
}