#pragma once

#include <vector>

#include "config.h"
#include "net/MqttClient.h"
#include "reporting/Reporter.h"

// Topic table: the only place topic strings live. Gate and spot topics are
// back-end test topics; CLAUDE.md lists the planned per-device ones.
#define TOPIC_STATUS TOPIC_ROOT "/" DEVICE_ID "/status"  // online / offline (Last Will)
#define TOPIC_MODE TOPIC_ROOT "/" DEVICE_ID "/mode"
#define TOPIC_GATE TOPIC_ROOT "/entrance"
#define TOPIC_SPOTS TOPIC_ROOT "/spots"

// Turns reports into MQTT topics + JSON. The only class that knows the
// message format; a LoRaWAN reporter would sit beside it.
// retain = false for brokers that reject retained messages (the cloud broker):
// then nothing is retained and the mode (only useful retained) is not sent.
class MqttReporter : public Reporter, public ConnectionListener {
 public:
  MqttReporter(MqttClient &mqtt, bool retain) : mqtt_(mqtt), retain_(retain) {}

  void modeChanged(const Mode &mode) override;
  void carPassed(const GateEvent &event) override;
  void spotChanged(const SpotEvent &event) override;
  void onConnected() override;  // re-sends retained state lost while offline

 private:
  void publishMode();
  void publishSpot(const SpotEvent &event);

  MqttClient &mqtt_;
  const bool retain_;
  const char *mode_ = nullptr;
  std::vector<SpotEvent> spots_;  // latest state per spot
};
