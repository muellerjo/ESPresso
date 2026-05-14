#include "wifihandler.h"
#include "sdcard.h"
#include <WiFi.h>

WiFiHandler wifiConn;

bool WiFiHandler::connect() {
  File f = sdCard.openFile("/wifi.txt");
  if (!f) {
    Serial.println("WiFi: kein /wifi.txt");
    return false;
  }

  char ssid[64] = {};
  char password[64] = {};

  while (f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();
    int eq = line.indexOf('=');
    if (eq < 0) continue;
    String key = line.substring(0, eq);
    String val = line.substring(eq + 1);
    key.trim(); val.trim();
    if      (key == "ssid")     val.toCharArray(ssid,     sizeof(ssid));
    else if (key == "password") val.toCharArray(password, sizeof(password));
  }
  f.close();

  if (strlen(ssid) == 0) {
    Serial.println("WiFi: kein SSID in /wifi.txt");
    return false;
  }

  Serial.printf("WiFi: verbinde mit %s...\n", ssid);
  WiFi.begin(ssid, password);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start > CONNECT_TIMEOUT_MS) {
      Serial.println("WiFi: Timeout");
      WiFi.disconnect(true);
      return false;
    }
    delay(200);
  }

  WiFi.setSleep(false); // disable modem sleep — prevents periodic packet gaps during audio streaming
  active = true;
  Serial.printf("WiFi: verbunden, IP=%s RSSI=%d dBm\n",
                WiFi.localIP().toString().c_str(), WiFi.RSSI());
  return true;
}

void WiFiHandler::disconnect() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  active = false;
  Serial.println("WiFi: aus");
}

bool WiFiHandler::isConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

bool WiFiHandler::isActive() const {
  return active;
}

int WiFiHandler::getRSSIBars() const {
  if (!active)        return -1;
  if (!isConnected()) return  0;
  int rssi = WiFi.RSSI();
  if (rssi > -60) return 3;
  if (rssi > -70) return 2;
  return 1;
}
