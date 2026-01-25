#include "displayhandler.h"
#include "audiohandler.h"
#include "config.h"
#include <U8g2lib.h>
#include <Wire.h>

DisplayHandler display;

U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

bool DisplayHandler::begin() {
  Serial.print("Display init... ");
  Wire.begin(DISPLAY_SDA, DISPLAY_SCL);
  u8g2.begin();
  Serial.println("OK");
  showText("Starting...");
  return true;
}

void DisplayHandler::showText(const char* text) {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB14_tr);
  u8g2.drawStr(0, 30, text);
  u8g2.sendBuffer();
}

void DisplayHandler::showCard(const char* cardID) {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 15, "Karte:");
  u8g2.setFont(u8g2_font_7x13B_tf);
  u8g2.drawStr(0, 35, cardID);
  u8g2.sendBuffer();
}

void DisplayHandler::loop() {
  // Update every 250ms only if state changed
  if (millis() - lastUpdate < 250) return;
  lastUpdate = millis();

  bool playing = audio.isPlaying();
  bool paused = audio.isPaused();
  int track = audio.getCurrentTrack();
  int total = audio.getTotalTracks();

  // Check if state changed
  if (playing == lastPlaying && paused == lastPaused && track == lastTrack) {
    return;
  }

  lastPlaying = playing;
  lastPaused = paused;
  lastTrack = track;

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);

  if (paused) {
    u8g2.drawStr(0, 15, "Pausiert");
  } else if (playing) {
    u8g2.drawStr(0, 15, "Spielt");
  } else {
    u8g2.drawStr(0, 15, "Bereit");
  }

  if (total > 0) {
    char info[20];
    sprintf(info, "Track %d / %d", track, total);
    u8g2.setFont(u8g2_font_ncenB14_tr);
    u8g2.drawStr(0, 45, info);
  }

  u8g2.sendBuffer();
}