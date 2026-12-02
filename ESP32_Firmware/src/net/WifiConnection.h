#pragma once

class WifiConnection {
 public:
  void begin(const char *ssid, const char *password);
  void poll();  // logs when the connection comes up or drops
  bool connected() const;

 private:
  bool wasConnected_ = false;
};
