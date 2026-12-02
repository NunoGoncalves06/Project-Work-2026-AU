#include "reporting/MqttReporter.h"

#include <stdio.h>
#include <string.h>

#include "modes/Mode.h"

void MqttReporter::modeChanged(const Mode &mode) {
  mode_ = mode.name();
  publishMode();
}

void MqttReporter::carPassed(const GateEvent &event) {
  char payload[128];
  snprintf(payload, sizeof(payload), "{\"device_id\": %lu, \"dir\": %d}",
           (unsigned long)event.deviceNum, event.direction == Direction::Enter ? 1 : -1);
  mqtt_.publish(TOPIC_GATE, payload, false);
}

void MqttReporter::spotChanged(const SpotEvent &event) {
  bool known = false;
  for (SpotEvent &spot : spots_) {
    if (strcmp(spot.spotId, event.spotId) == 0) {
      spot.occupied = event.occupied;
      known = true;
    }
  }
  if (!known) spots_.push_back(event);
  publishSpot(event);
}

void MqttReporter::onConnected() {
  publishMode();
  for (const SpotEvent &spot : spots_) publishSpot(spot);
}

void MqttReporter::publishMode() {
  if (mode_ && retain_) mqtt_.publish(TOPIC_MODE, mode_, true);
}

// Retained (where allowed), so a dashboard that subscribes later still sees the current state.
void MqttReporter::publishSpot(const SpotEvent &event) {
  char payload[64];
  snprintf(payload, sizeof(payload), "{\"device_id\": %lu, \"occupied\": %s}",
           (unsigned long)event.deviceNum, event.occupied ? "true" : "false");
  mqtt_.publish(TOPIC_SPOTS, payload, retain_);
}
