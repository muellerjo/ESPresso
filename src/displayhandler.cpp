#include "displayhandler.h"
#include "audiohandler.h"
#include "config.h"
#include <U8g2lib.h>
#include <Wire.h>

DisplayHandler display;

U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// ── Layout constants ──────────────────────────────────────────────────────────
static const int ICON_W      = 12;  // status icon width
static const int ICON_X      = 0;
static const int ICON_Y      = 1;   // top of icon
static const int NAME_X      = ICON_W + 3;
static const int NAME_Y      = 12;  // baseline row1 (font 7x13B)
static const int SEP_Y       = 14;
static const int TRACK_Y     = 25;  // baseline row2 (font 6x10)
static const int BAR1_Y      = 28;  // track progress bar top    (y=28..38)
static const int BAR1_H      = 11;
static const int BAR_LABEL_Y = 48;  // "3/12" baseline (top≈42, between bars)
static const int BAR2_Y      = 52;  // playlist progress bar top (y=52..62)
static const int BAR2_H      = 11;
static const int BAR_W       = 128;

// Scroll: 1 pixel every N ms
static const unsigned long SCROLL_INTERVAL = 60;
static const unsigned long SCROLL_PAUSE_MS = 2000;

// ── Helpers ───────────────────────────────────────────────────────────────────

static void displayTaskFn(void*) {
  for (;;) {
    display.drawScreen();
    vTaskDelay(pdMS_TO_TICKS(300));
  }
}

bool DisplayHandler::begin() {
  Serial.print("Display init... ");
  Wire.setClock(400000);  // 400 kHz fast-mode: sendBuffer ~23 ms instead of ~95 ms
  Wire.begin(DISPLAY_SDA, DISPLAY_SCL);
  u8g2.begin();
  showText("Starting...");
  // Pin display to core 0 so I2C blocking never starves the audio copier on core 1
  xTaskCreatePinnedToCore(displayTaskFn, "display", 4096, NULL, 1, NULL, 0);
  Serial.println("OK");
  return true;
}

void DisplayHandler::showText(const char* text) {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_7x13B_tf);
  u8g2.drawStr(0, 30, text);
  u8g2.sendBuffer();
}

void DisplayHandler::showCard(const char* /*cardID*/) {
  // Card ID is no longer shown; the playlist name takes over once audio starts.
  // Keep stub for main.cpp compatibility.
}

void DisplayHandler::tickScroll(int textPx, int areaPx, int &offset,
                                 unsigned long &lastTime, bool &paused,
                                 unsigned long &pauseStart) {
  if (textPx <= areaPx) { offset = 0; return; }
  unsigned long now = millis();
  if (paused) {
    if (now - pauseStart >= SCROLL_PAUSE_MS) { paused = false; offset = 0; }
    return;
  }
  // Advance by however many intervals elapsed — keeps apparent speed constant
  // regardless of how often drawScreen() is called.
  unsigned long elapsed = now - lastTime;
  if (elapsed >= SCROLL_INTERVAL) {
    int steps = (int)(elapsed / SCROLL_INTERVAL);
    lastTime += (unsigned long)steps * SCROLL_INTERVAL;
    offset += steps;
    if (offset >= textPx - areaPx) {
      offset = textPx - areaPx;
      paused = true;
      pauseStart = now;
    }
  }
}

void DisplayHandler::drawProgressBar(int x, int y, int w, int h, float progress) {
  u8g2.drawRFrame(x, y, w, h, 3);
  int fill = (int)((w - 6) * constrain(progress, 0.0f, 1.0f));
  if (fill > 0) {
    u8g2.drawBox(x + 3, y + 3, fill, h - 6);
  }
}

void DisplayHandler::drawStatusIcon(int x, int y, bool playing, bool paused) {
  if (paused) {
    // Two vertical bars
    u8g2.drawBox(x,     y, 4, 10);
    u8g2.drawBox(x + 6, y, 4, 10);
  } else if (playing) {
    // Filled right-pointing triangle
    for (int i = 0; i < 6; i++) {
      u8g2.drawVLine(x + i, y + i, 10 - i * 2 + 1);
    }
  } else {
    // Idle: small circle
    u8g2.drawCircle(x + 5, y + 5, 5);
  }
}

// ── Main draw ─────────────────────────────────────────────────────────────────

void DisplayHandler::drawScreen() {
  bool    playing  = audio.isPlaying();
  bool    paused   = audio.isPaused();
  int     track    = audio.getCurrentTrack();
  int     total    = audio.getTotalTracks();
  float   tProg    = audio.getTrackProgress();
  float   plProg   = audio.getPlaylistProgress();
  String  plName   = audio.getPlaylistName();
  String  trName   = audio.getTrackName();

  // Reset scroll offsets when content changes
  if (plName != lastPlaylistName) {
    scrollPL = 0; scrollPLPaused = false; lastPlaylistName = plName;
  }
  if (trName != lastTrackName) {
    scrollTR = 0; scrollTRPaused = false; lastTrackName = trName;
  }

  u8g2.clearBuffer();

  // ── Row 1: status icon + playlist name ─────────────────────────────────────
  drawStatusIcon(ICON_X, ICON_Y, playing, paused);

  u8g2.setFont(u8g2_font_7x13B_tf);
  int nameAreaW = 128 - NAME_X;
  int namePx    = u8g2.getStrWidth(plName.c_str());
  tickScroll(namePx, nameAreaW, scrollPL, scrollPLTime, scrollPLPaused, scrollPLPauseStart);
  u8g2.setClipWindow(NAME_X, 0, 127, SEP_Y - 1);
  u8g2.drawStr(NAME_X - scrollPL, NAME_Y, plName.length() > 0 ? plName.c_str() : "ESPresso");
  u8g2.setMaxClipWindow();

  // ── Separator ──────────────────────────────────────────────────────────────
  u8g2.drawHLine(0, SEP_Y, 128);

  // ── Row 2: track name (scrolling) ──────────────────────────────────────────
  u8g2.setFont(u8g2_font_6x10_tf);
  int trAreaW = 128;
  int trPx    = u8g2.getStrWidth(trName.c_str());
  tickScroll(trPx, trAreaW, scrollTR, scrollTRTime, scrollTRPaused, scrollTRPauseStart);
  u8g2.setClipWindow(0, SEP_Y + 1, 127, TRACK_Y + 1);
  u8g2.drawStr(-scrollTR, TRACK_Y, trName.length() > 0 ? trName.c_str() : "Karte einlegen");
  u8g2.setMaxClipWindow();

  // ── Track progress bar ─────────────────────────────────────────────────────
  if (total > 0) {
    drawProgressBar(0, BAR1_Y, BAR_W, BAR1_H, tProg);
  } else {
    u8g2.drawRFrame(0, BAR1_Y, BAR_W, BAR1_H, 3);
  }

  // ── "Track X / Y" label ────────────────────────────────────────────────────
  if (total > 0) {
    char label[16];
    snprintf(label, sizeof(label), "%d / %d", track, total);
    u8g2.setFont(u8g2_font_5x7_tf);
    int lw = u8g2.getStrWidth(label);
    u8g2.drawStr(128 - lw, BAR_LABEL_Y, label);
  }

  // ── Playlist progress bar ──────────────────────────────────────────────────
  if (total > 0) {
    drawProgressBar(0, BAR2_Y, BAR_W, BAR2_H, plProg);
  } else {
    u8g2.drawRFrame(0, BAR2_Y, BAR_W, BAR2_H, 3);
  }

  u8g2.sendBuffer();
}

// ── Loop ──────────────────────────────────────────────────────────────────────
// Display is driven by a FreeRTOS task on core 0 (started in begin()).
// This stub keeps main.cpp's display.loop() call valid.
void DisplayHandler::loop() {}
