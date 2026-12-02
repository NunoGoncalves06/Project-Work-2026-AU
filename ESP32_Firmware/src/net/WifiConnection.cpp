#include "net/WifiConnection.h"

#include <WiFi.h>

void WifiConnection::begin(const char *ssid, const char *password) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);  // auto-reconnects after drops
}

bool WifiConnection::connected() const { return WiFi.status() == WL_CONNECTED; }

void WifiConnection::poll() {
  bool now = connected();
  if (now == wasConnected_) return;
  wasConnected_ = now;
  if (now) {
    Serial.printf("WiFi connected, IP %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("WiFi lost");
  }
}
