#include "radiohandler.h"
#include "audiohandler.h"
#include "wifihandler.h"
#include "displayhandler.h"
#include "AudioTools.h"
#include "AudioTools/Communication/HTTP/ICYStream.h"
#include <freertos/stream_buffer.h>

RadioHandler radio;

static audio_tools::ICYStream* urlStream  = nullptr;
static unsigned long           s_failedAt  = 0;
static char                    s_failedUrl[512] = ""; // cooldown is per-URL, not global
static const unsigned long     COOLDOWN_MS = 12000;

// ── Heap reservation ───────────────────────────────────────────────────────
// Pre-allocated at startup from clean heap before fragmentation accumulates.
// Released before WiFi/SSL so mbedTLS finds a contiguous block; reclaimed in
// stop() after urlStream->end() frees the SSL buffers, keeping it available
// for the next connect without needing a fresh contiguous region.
static const int RESERVATION_SIZE = 20 * 1024;
static uint8_t*  s_reservation    = nullptr;

static void reservationFree() {
  if (s_reservation) { free(s_reservation); s_reservation = nullptr; }
}

static void reservationReclaim() {
  if (!s_reservation) s_reservation = (uint8_t*)malloc(RESERVATION_SIZE);
  if (!s_reservation) Serial.println("Radio: Heap-Reservation fehlgeschlagen");
}

// ── Network jitter buffer ───────────────────────────────────────────────────
// A dedicated fill task reads from ICYStream (TCP) into a FreeRTOS StreamBuffer.
// The decoder reads from a thin Stream wrapper over the buffer.
// This decouples WiFi burst/gap timing from the decoder and absorbs ~2 s of
// jitter at 128 kbps without any I2S restarts or heap tricks.
static const size_t         NET_BUF_SIZE = 32 * 1024;
static StreamBufferHandle_t s_netBuf     = nullptr;

// Thin Arduino Stream over the FreeRTOS StreamBuffer (non-blocking reads).
class NetBufStream : public Stream {
public:
  int available() override {
    return s_netBuf ? (int)xStreamBufferBytesAvailable(s_netBuf) : 0;
  }
  size_t readBytes(char* buf, size_t len) override {
    if (!s_netBuf) return 0;
    return xStreamBufferReceive(s_netBuf, buf, len, 0); // non-blocking
  }
  int read() override {
    uint8_t b;
    return readBytes((char*)&b, 1) > 0 ? (int)b : -1;
  }
  int peek() override { return -1; }
  size_t write(uint8_t) override { return 0; }
  void flush() override {}
};
static NetBufStream s_netBufStream;

static volatile bool s_fillStop = false;
static TaskHandle_t  s_fillTask = nullptr;

static void fillTaskFn(void*) {
  uint8_t chunk[512];
  while (!s_fillStop) {
    if (urlStream && urlStream->available() > 0) {
      int n = urlStream->readBytes(chunk, sizeof(chunk));
      if (n > 0) xStreamBufferSend(s_netBuf, chunk, n, pdMS_TO_TICKS(20));
    } else {
      vTaskDelay(pdMS_TO_TICKS(5));
    }
  }
  s_fillTask = nullptr;
  vTaskDelete(nullptr);
}

static void killFillTask() {
  if (!s_fillTask) return;
  s_fillStop = true;
  unsigned long t = millis();
  while (s_fillTask && millis() - t < 500) vTaskDelay(pdMS_TO_TICKS(10));
  if (s_fillTask) { vTaskDelete(s_fillTask); s_fillTask = nullptr; }
  s_fillStop = false;
}

static void freeNetBuf() {
  if (s_netBuf) { vStreamBufferDelete(s_netBuf); s_netBuf = nullptr; }
}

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

bool RadioHandler::begin() {
  reservationReclaim();
  return s_reservation != nullptr;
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
  // Order: connect task → audio task → fill task → stream buffer
  // Each layer must stop before the layer that owns its input is torn down.
  killConnTask();
  audio.stop();            // kill radioLoopTask (reader of s_netBufStream)
  killFillTask();          // kill fill task (writer to s_netBuf)
  freeNetBuf();            // release jitter buffer
  reservationFree();       // release reserved heap before WiFi/SSL
  audio.freeDecoderHeap(); // free ~29 KB Helix heap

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

  // 16 KB stack: SSL handshake (mbedTLS) uses heap, not stack — keep stack lean
  xTaskCreatePinnedToCore(connectTask, "radioconn", 16384, nullptr, 3, &s_connTask, 0);
  Serial.printf("Radio: verbinde %s\n", s_connName);
  return true;
}

void RadioHandler::loop() {
  if (s_connState == CS_READY) {
    s_connState = CS_IDLE;
    s_failedAt  = 0;
    s_failedUrl[0] = '\0';

    s_netBuf = xStreamBufferCreate(NET_BUF_SIZE, 1);
    if (s_netBuf) {
      s_fillStop = false;
      // Priority 6 > radioLoopTask (5): fill runs first; blocks on full buffer,
      // letting the decoder drain — natural back-pressure without busy-waiting.
      xTaskCreatePinnedToCore(fillTaskFn, "radiofill", 4096, nullptr, 6, &s_fillTask, 0);
      audio.beginRadioStream(s_netBufStream, String(s_connName));
      Serial.printf("Radio: %s (32 KB Puffer)\n", s_connName);
    } else {
      // Heap too fragmented — stream directly without buffering
      audio.beginRadioStream(*urlStream, String(s_connName));
      Serial.printf("Radio: %s (kein Puffer, Heap voll)\n", s_connName);
    }
    active = true;
  } else if (s_connState == CS_FAILED) {
    s_connState = CS_IDLE;
    active = false;
    reservationReclaim(); // connect task already called urlStream->end()
    display.showError("Radio Fehler", 3000);
  } else if (active && audio.checkStreamDrop()) {
    Serial.println("Radio: Stream unterbrochen, reconnect...");
    char buf[640];
    snprintf(buf, sizeof(buf), "%s|%s", s_connUrl, s_connName);
    play(buf);
  }
}

void RadioHandler::stop() {
  killConnTask();        // sets CS_IDLE immediately so display stops "Verbinde..."
  s_connState = CS_IDLE; // override CS_READY if task succeeded during the 500 ms wait
  audio.setRadioMode(false);
  audio.stop();          // kill radioLoopTask (reader of s_netBufStream)
  killFillTask();        // kill fill task (writer to s_netBuf) — after reader is dead
  if (urlStream) urlStream->end(); // safe: both tasks dead, we own urlStream now
  freeNetBuf();          // free jitter buffer after urlStream is closed
  reservationReclaim();  // urlStream->end() freed SSL buffers — reclaim reservation
  active = false;
}
