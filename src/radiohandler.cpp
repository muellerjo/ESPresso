#include "radiohandler.h"
#include "audiohandler.h"
#include "wifihandler.h"
#include "displayhandler.h"
#include "AudioTools.h"
#include "AudioTools/Communication/HTTP/ICYStream.h"

RadioHandler radio;

static audio_tools::ICYStream* urlStream  = nullptr;
static unsigned long           s_failedAt  = 0;
static char                    s_failedUrl[512] = ""; // cooldown is per-URL, not global
static const unsigned long     COOLDOWN_MS = 12000;

// ── Async connection state ──────────────────────────────────────────────────
// urlStream->begin() blocks Core 1 for 15-30 s on DNS/TCP failure.
// Running it on Core 0 keeps RFID, buttons, and display responsive.

enum ConnState : uint8_t { CS_IDLE, CS_CONNECTING, CS_READY, CS_FAILED };
static volatile ConnState s_connState = CS_IDLE;
static volatile bool      s_connStop  = false;
static TaskHandle_t       s_connTask  = nullptr;
static char               s_connUrl[512];
static char               s_connName[128];

static void icyCallback(audio_tools::MetaDataType type, const char* str, int len) {
  if (type == audio_tools::Title) {
    String t = String(str, len);
    t.trim();
    audio.setRadioTitle(t);
  }
}

static void connectTask(void*) {
  if (!urlStream) {
    urlStream = new audio_tools::ICYStream(4096); // 4 KB read buffer — sufficient for radio streams
  } else {
    urlStream->end();
  }
  urlStream->setMetadataCallback(icyCallback);

  bool ok = !s_connStop && urlStream->begin(s_connUrl);

  if (ok && !s_connStop) {
    s_connState = CS_READY;
  } else {
    if (!s_connStop) {
      s_failedAt = millis();
      strncpy(s_failedUrl, s_connUrl, sizeof(s_failedUrl) - 1);
      s_failedUrl[sizeof(s_failedUrl) - 1] = '\0';
      Serial.printf("Radio: Fehler %s\n", s_connUrl);
    }
    // Set CS_FAILED BEFORE urlStream->end() — end() may block briefly while
    // closing a partial TCP connection, and the main loop must see the failure
    // immediately so it stops reporting CS_CONNECTING.
    s_connState = CS_FAILED;
    urlStream->end();
  }
  s_connTask = nullptr;
  vTaskDelete(nullptr);
}

// Wait up to 500 ms for voluntary exit, then force-kill.
// Safe: connect task holds no I2S semaphores, only lwIP/network resources.
static void killConnTask() {
  if (!s_connTask) return;
  s_connState = CS_IDLE; // tell display immediately — task cleanup happens below
  s_connStop  = true;
  unsigned long t = millis();
  while (s_connTask && millis() - t < 500) vTaskDelay(pdMS_TO_TICKS(10));
  if (s_connTask) { vTaskDelete(s_connTask); s_connTask = nullptr; }
  s_connStop  = false;
  // urlStream cleanup left to caller: stop() calls end() after, next connectTask
  // calls end() at its start — avoids blocking inside killConnTask itself.
}

bool RadioHandler::isConnecting() const { return s_connState == CS_CONNECTING; }
const char* RadioHandler::getConnectingName() const { return s_connName; }

bool RadioHandler::play(const char* urlWithName) {
  String s = String(urlWithName);
  int pipe  = s.indexOf('|');
  String url  = (pipe >= 0) ? s.substring(0, pipe) : s;
  String name = (pipe >= 0) ? s.substring(pipe + 1) : String("Web Radio");
  url.trim(); name.trim();

  // Cooldown is per-URL: only block the station that actually failed.
  // Other stations (different URL) can still be tried immediately.
  if (s_failedAt > 0 && millis() - s_failedAt < COOLDOWN_MS
      && strcmp(s_failedUrl, url.c_str()) == 0) {
    Serial.println("Radio: Cooldown, warte...");
    return false;
  }

  // If already connecting to the same URL, don't restart.
  if (s_connState == CS_CONNECTING && strcmp(s_connUrl, url.c_str()) == 0) {
    return false;
  }

  // Different URL while connecting (or idle) — cancel previous and restart.
  // killConnTask first: stops any in-flight urlStream->end(), then audio.stop()
  // kills the play task (reader). Order matters — reader must stop after owner.
  killConnTask();
  audio.stop();            // kill radio playback task — no concurrent urlStream access
  audio.freeDecoderHeap(); // free ~29 KB Helix heap before HTTP(S) connect

  // Set name/state early so display shows "Verbinde..." during the WiFi phase too
  strncpy(s_connUrl,  url.c_str(),  sizeof(s_connUrl)  - 1); s_connUrl[sizeof(s_connUrl)  - 1] = '\0';
  strncpy(s_connName, name.c_str(), sizeof(s_connName) - 1); s_connName[sizeof(s_connName) - 1] = '\0';
  s_connState = CS_CONNECTING;

  if (!wifiConn.isConnected()) {
    if (!wifiConn.connect()) {
      s_connState = CS_FAILED; // radio.loop() will transition to IDLE and show error
      s_failedAt = millis();
      strncpy(s_failedUrl, url.c_str(), sizeof(s_failedUrl) - 1);
      s_failedUrl[sizeof(s_failedUrl) - 1] = '\0';
      active = false;
      return false;
    }
  }

  // 16 KB stack: SSL handshake (mbedTLS) needs more than the radio play task
  xTaskCreatePinnedToCore(connectTask, "radioconn", 16384, nullptr, 3, &s_connTask, 0);
  Serial.printf("Radio: verbinde %s\n", s_connName);
  return true;
}

void RadioHandler::loop() {
  if (s_connState == CS_READY) {
    s_connState = CS_IDLE;
    s_failedAt  = 0;
    s_failedUrl[0] = '\0';
    audio.beginRadioStream(*urlStream, String(s_connName));
    active = true;
    Serial.printf("Radio: %s\n", s_connName);
  } else if (s_connState == CS_FAILED) {
    s_connState = CS_IDLE;
    active = false;
    display.showError("Radio Fehler", 3000);
  }
}

void RadioHandler::stop() {
  killConnTask();        // sets CS_IDLE immediately so display stops "Verbinde..."
  s_connState = CS_IDLE; // override CS_READY if task succeeded during the 500 ms wait
  audio.setRadioMode(false);
  audio.stop();
  if (urlStream) urlStream->end(); // safe: task is dead, we own urlStream now
  active = false;
}
