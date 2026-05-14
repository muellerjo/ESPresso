#include "displayhandler.h"
#include "audiohandler.h"
#include "radiohandler.h"
#include "pairinghandler.h"
#include "wifihandler.h"
#include "config.h"
#include <U8g2lib.h>
#include <Wire.h>

DisplayHandler display;

U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// ── Layout constants ──────────────────────────────────────────────────────────
static const int ICON_W      = 12;  // status icon width
static const int ICON_X      = 0;
static const int ICON_Y      = 1;   // top of icon
static const int WIFI_W      = 10;  // WiFi icon width (9 px icon + 1 px gap)
static const int BAT_W       = 15;  // battery icon total width (13 body + 2 nub)
static const int BAT_X       = 128 - BAT_W;          // right-aligned
static const int WIFI_X      = BAT_X - 2 - WIFI_W;   // just left of battery
static const int BAT_Y       = 2;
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
  bool sleeping = false;
  for (;;) {
    bool timedOut = display.isTimedOut();
    if (audio.isPlaying() && audio.isRadioMode()) timedOut = false;
    if (radio.isConnecting()) timedOut = false;

    if (timedOut && !sleeping) {
      u8g2.setPowerSave(1);
      sleeping = true;
    } else if (!timedOut && sleeping) {
      u8g2.setPowerSave(0);
      sleeping = false;
    }

    if (!sleeping) {
      if (pairing.isActive()) {
        display.drawPairingScreen();
      } else {
        display.drawScreen();
      }
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

bool DisplayHandler::begin() {
  Serial.print("Display init... ");
  Wire.setClock(400000);
  Wire.begin(DISPLAY_SDA, DISPLAY_SCL);
  u8g2.begin();
  lastActivityMs = millis();  // keep display on during boot
  showText("Starting...");
  Serial.println("OK");
  return true;
}

void DisplayHandler::notifyActivity() {
  lastActivityMs = millis();
}

void DisplayHandler::startTask() {
  // Called after all hardware is ready so the task never shows stale state
  // during setup or a misleading idle screen when init failed.
  xTaskCreatePinnedToCore(displayTaskFn, "display", 4096, NULL, 1, NULL, 0);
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

void DisplayHandler::showError(const char* msg, unsigned long durationMs) {
  strncpy(errorMsg, msg, sizeof(errorMsg) - 1);
  errorMsg[sizeof(errorMsg) - 1] = '\0';
  errorUntilMs = millis() + durationMs;
  notifyActivity();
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

// ── Battery ───────────────────────────────────────────────────────────────────

static int readBatteryPercent() {
  // 11dB attenuation: ADC input range 0..3.3 V (divider output: 1.5 V at 3.0 V bat, 2.1 V at 4.2 V)
  analogSetPinAttenuation(BATTERY_PIN, ADC_11db);
  long sum = 0;
  for (int i = 0; i < 8; i++) sum += analogReadMilliVolts(BATTERY_PIN);
  float v = (sum / 8.0f / 1000.0f) * VOLTAGE_DIVIDER;  // calibrated mV → actual battery V

  // Li-Ion discharge curve — linear between measured breakpoints
  static const float vt[] = {2.50f, 2.88f, 3.08f, 3.32f, 3.46f, 3.60f, 3.72f, 3.84f, 3.98f, 4.06f, 4.20f};
  static const int   pt[] = {    0,    10,    20,    30,    40,    50,    60,    70,    80,    90,   100};
  static const int   n    = sizeof(pt) / sizeof(pt[0]);

  if (v <= vt[0])    return 0;
  if (v >= vt[n-1])  return 100;
  for (int i = 1; i < n; i++) {
    if (v <= vt[i]) {
      float frac = (v - vt[i-1]) / (vt[i] - vt[i-1]);
      return pt[i-1] + (int)(frac * (pt[i] - pt[i-1]));
    }
  }
  return 100;
}

void DisplayHandler::drawBatteryIcon(int x, int y, int pct) {
  u8g2.drawRFrame(x, y, 13, 8, 1);        // body outline
  u8g2.drawBox(x + 13, y + 2, 2, 4);      // nub
  int fill = (int)(11.0f * pct / 100.0f);
  if (fill > 0) u8g2.drawBox(x + 1, y + 1, fill, 6);
}

void DisplayHandler::drawWiFiIcon(int x, int y, int bars) {
  // Concentric arc WiFi symbol, 9×9 px, center at bottom.
  // bars=-1: WiFi off — arcs with diagonal slash
  // bars=0 : no signal  — dot only
  // bars=1-3: dot + that many arcs (inner → outer)
  int cx = x + 4;
  int cy = y + 8;  // arc center sits at bottom edge; arcs open upward

  u8g2.setClipWindow(x, y, x + 9, y + 8);

  if (bars == -1) {
    // Deactivated: show the WiFi outline so the symbol is recognisable,
    // then cross it out with a diagonal slash.
    u8g2.drawCircle(cx, cy, 2, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
    u8g2.drawCircle(cx, cy, 4, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
    u8g2.drawCircle(cx, cy, 6, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
    u8g2.drawLine(x, y + 8, x + 9, y);  // slash: bottom-left → top-right
  } else {
    u8g2.drawPixel(cx, cy);  // center dot
    if (bars >= 1) u8g2.drawCircle(cx, cy, 2, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
    if (bars >= 2) u8g2.drawCircle(cx, cy, 4, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
    if (bars >= 3) u8g2.drawCircle(cx, cy, 6, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
  }

  u8g2.setMaxClipWindow();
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

// ── Battery cache (avoids 8 ADC reads on every 100ms frame) ──────────────────
static int           s_batPct    = -1;
static unsigned long s_batLastMs = 0;

// ── Main draw ─────────────────────────────────────────────────────────────────

void DisplayHandler::drawScreen() {
  // Error overlay: show full-screen error message for the requested duration
  if (millis() < errorUntilMs) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_7x13B_tf);
    int ew = u8g2.getUTF8Width(errorMsg);
    u8g2.drawUTF8((128 - ew) / 2, 38, errorMsg);
    u8g2.sendBuffer();
    return;
  }

  bool    isConnecting = radio.isConnecting();
  bool    isRadio  = audio.isRadioMode();
  bool    playing  = audio.isPlaying();
  bool    paused   = audio.isPaused();
  // During connecting, show the pending station name in the top row
  String  plName   = isConnecting ? String(radio.getConnectingName()) : audio.getPlaylistName();
  String  trName   = audio.getTrackName();

  // Reset scroll offsets when content changes
  if (plName != lastPlaylistName) {
    scrollPL = 0; scrollPLPaused = false; lastPlaylistName = plName;
  }
  if (trName != lastTrackName) {
    scrollTR = 0; scrollTRPaused = false; lastTrackName = trName;
  }

  unsigned long now = millis();
  if (s_batPct < 0 || now - s_batLastMs >= 10000) {
    s_batPct    = readBatteryPercent();
    s_batLastMs = now;
  }
  int batPct   = s_batPct;
  int wifiBars = wifiConn.getRSSIBars();

  u8g2.clearBuffer();

  // ── Row 1: status icon + name + wifi + battery (same for both modes) ───────
  drawStatusIcon(ICON_X, ICON_Y, playing, paused);
  drawWiFiIcon(WIFI_X, BAT_Y, wifiBars);
  drawBatteryIcon(BAT_X, BAT_Y, batPct);

  u8g2.setFont(u8g2_font_7x13B_tf);
  int nameAreaW = WIFI_X - NAME_X - 2;
  int namePx    = u8g2.getUTF8Width(plName.c_str());
  tickScroll(namePx, nameAreaW, scrollPL, scrollPLTime, scrollPLPaused, scrollPLPauseStart);
  u8g2.setClipWindow(NAME_X, 0, WIFI_X - 3, SEP_Y - 1);
  u8g2.drawUTF8(NAME_X - scrollPL, NAME_Y, plName.length() > 0 ? plName.c_str() : "ESPresso");
  u8g2.setMaxClipWindow();

  // ── Separator ──────────────────────────────────────────────────────────────
  u8g2.drawHLine(0, SEP_Y, 128);

  if (isConnecting) {
    // ── Connecting: animated dots + WiFi bars already shown in top row ────────
    u8g2.setFont(u8g2_font_7x13B_tf);
    static const char* const dots[] = {"Verbinde", "Verbinde.", "Verbinde..", "Verbinde..."};
    uint8_t phase = (millis() / 400) % 4;
    int cw = u8g2.getStrWidth(dots[phase]);
    u8g2.drawStr((128 - cw) / 2, 40, dots[phase]);

  } else if (isRadio) {
    // ── Radio mode: large scrolling song title + blinking LIVE dot ───────────

    // Song title in the bold font — same size as the station name row for
    // visual weight. Clip to the area above the LIVE indicator.
    u8g2.setFont(u8g2_font_7x13B_tf);
    int trPx = u8g2.getUTF8Width(trName.c_str());
    tickScroll(trPx, 128, scrollTR, scrollTRTime, scrollTRPaused, scrollTRPauseStart);
    u8g2.setClipWindow(0, SEP_Y + 1, 127, 47);
    u8g2.drawUTF8(-scrollTR, 34,
                  trName.length() > 0 ? trName.c_str() : "Verbinde...");
    u8g2.setMaxClipWindow();

    // Blinking live indicator — disc blinks at ~1 Hz, "LIVE" text is static
    u8g2.setFont(u8g2_font_5x7_tf);
    int liveW  = u8g2.getStrWidth("LIVE");
    int totalW = 9 + liveW;          // disc(6px) + gap(3px) + text
    int lx     = (128 - totalW) / 2;
    if ((millis() / 500) % 2 == 0) { // blink every 500 ms
      u8g2.drawDisc(lx + 3, 57, 3);
    }
    u8g2.drawStr(lx + 9, 62, "LIVE");

  } else {
    // ── SD card mode: track name + dual progress bars ────────────────────────
    int   track  = audio.getCurrentTrack();
    int   total  = audio.getTotalTracks();
    float tProg  = audio.getTrackProgress();
    float plProg = audio.getPlaylistProgress();

    u8g2.setFont(u8g2_font_6x10_tf);
    int trPx = u8g2.getUTF8Width(trName.c_str());
    tickScroll(trPx, 128, scrollTR, scrollTRTime, scrollTRPaused, scrollTRPauseStart);
    u8g2.setClipWindow(0, SEP_Y + 1, 127, TRACK_Y + 1);
    u8g2.drawUTF8(-scrollTR, TRACK_Y,
                  trName.length() > 0 ? trName.c_str() : "Karte einlegen");
    u8g2.setMaxClipWindow();

    if (total > 0) {
      drawProgressBar(0, BAR1_Y, BAR_W, BAR1_H, tProg);
    } else {
      u8g2.drawRFrame(0, BAR1_Y, BAR_W, BAR1_H, 3);
    }

    if (total > 0) {
      char label[16];
      snprintf(label, sizeof(label), "%d / %d", track, total);
      u8g2.setFont(u8g2_font_5x7_tf);
      int lw = u8g2.getStrWidth(label);
      u8g2.drawStr(128 - lw, BAR_LABEL_Y, label);
    }

    if (total > 0) {
      drawProgressBar(0, BAR2_Y, BAR_W, BAR2_H, plProg);
    } else {
      u8g2.drawRFrame(0, BAR2_Y, BAR_W, BAR2_H, 3);
    }
  }

  u8g2.sendBuffer();
}

// ── Pairing screen ────────────────────────────────────────────────────────────

void DisplayHandler::drawPairingScreen() {
  using S = PairingHandler::State;
  S state = pairing.getState();

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_7x13B_tf);

  // ── Header ─────────────────────────────────────────────────────────────────
  u8g2.drawStr(0, 12, "\x2a PAIRING");   // ★ as asterisk (latin1)
  u8g2.drawHLine(0, 14, 128);

  // ── Body by state ──────────────────────────────────────────────────────────
  if (state == S::WAIT_CARD) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(4, 32, "Karte auf Leser");
    u8g2.drawStr(4, 44, "legen...");

  } else if (state == S::CONFIRM_CARD) {
    u8g2.setFont(u8g2_font_5x7_tf);
    u8g2.drawStr(0, 26, "Unbekannte Karte:");
    u8g2.setFont(u8g2_font_6x10_tf);
    // Truncate card ID to fit
    char id[18]; snprintf(id, sizeof(id), "%.17s", pairing.getPendingCard());
    u8g2.drawStr(0, 38, id);
    u8g2.setFont(u8g2_font_5x7_tf);
    u8g2.drawStr(0, 52, "Play=Zuweisen  Andere=Nein");

  } else if (state == S::BROWSING) {
    // Current path (tiny)
    u8g2.setFont(u8g2_font_5x7_tf);
    const char* cp = pairing.getCurrentPath();
    int cpW = u8g2.getStrWidth(cp);
    // Right-truncate if too wide: show last chars
    if (cpW > 128) {
      int skip = 0;
      while (u8g2.getUTF8Width(cp + skip) > 122) skip++;
      u8g2.drawStr(0, 22, "...");
      u8g2.drawUTF8(18, 22, cp + skip);
    } else {
      u8g2.drawUTF8(0, 22, cp);
    }
    u8g2.drawHLine(0, 24, 128);

    // Entry list (4 visible rows)
    static const int ROW_H = 10;
    static const int ROW_Y0 = 25;

    int vTop  = pairing.getViewTop();
    int vCur  = pairing.getCursor();
    bool atRoot = pairing.isAtRoot();
    const String* entries    = pairing.getEntries();
    int           entryCount = pairing.getEntryCount();

    for (int row = 0; row < 4; row++) {
      int vi = vTop + row;         // virtual index
      int yTop = ROW_Y0 + row * ROW_H;
      int yTxt = yTop + ROW_H - 2; // baseline

      char label[22];
      if (vi == 0) {
        snprintf(label, sizeof(label), atRoot ? "[ Abbruch ]" : "[<- Zurueck]");
      } else if (vi == 1) {
        snprintf(label, sizeof(label), "[* WAEHLEN  ]");
      } else {
        int ei = vi - 2;
        if (ei >= entryCount) break;
        snprintf(label, sizeof(label), "%.20s/", entries[ei].c_str());
      }

      if (vi == vCur) {
        // Highlighted row
        u8g2.setDrawColor(1);
        u8g2.drawBox(0, yTop, 128, ROW_H);
        u8g2.setDrawColor(0);
        u8g2.setFont(u8g2_font_6x10_tf);
        u8g2.drawUTF8(2, yTxt, label);
        u8g2.setDrawColor(1);
      } else {
        u8g2.setFont(u8g2_font_6x10_tf);
        u8g2.drawUTF8(2, yTxt, label);
      }
    }

  } else if (state == S::SAVED) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(0, 30, "Gespeichert!");
    u8g2.setFont(u8g2_font_5x7_tf);
    char id[18]; snprintf(id, sizeof(id), "%.17s", pairing.getPendingCard());
    u8g2.drawStr(0, 44, id);
  }

  u8g2.sendBuffer();
}

// ── Loop ──────────────────────────────────────────────────────────────────────
// Display is driven by a FreeRTOS task on core 0 (started in begin()).
// This stub keeps main.cpp's display.loop() call valid.
void DisplayHandler::loop() {}
