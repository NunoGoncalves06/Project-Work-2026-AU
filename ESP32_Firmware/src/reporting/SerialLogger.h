#pragma once

#include <Arduino.h>

#include "modes/Mode.h"
#include "reporting/Reporter.h"

// Prints every report to the Serial Monitor; handy for checking sensor polarity.
class SerialLogger : public Reporter {
 public:
  void sensorChanged(const PresenceSensor &sensor) override {
    Serial.printf("%s %s\n", sensor.name(), sensor.active() ? "active" : "clear");
  }
  void modeChanged(const Mode &mode) override { Serial.printf("Mode: %s\n", mode.name()); }
  void carPassed(const GateEvent &event) override {
    Serial.printf("Car %s at %s (in %lu, out %lu)\n",
                  event.direction == Direction::Enter ? "entered" : "exited", event.gateId,
                  (unsigned long)event.enterTotal, (unsigned long)event.exitTotal);
  }
  void spotChanged(const SpotEvent &event) override {
    Serial.printf("%s %s\n", event.spotId, event.occupied ? "occupied" : "free");
  }
};
