#pragma once

#include <vector>

#include "modes/Mode.h"
#include "reporting/Reporter.h"

// Owns the sensors and the modes: polls the sensors every loop(), runs the
// active mode, and switches to the next mode on request (button press).
class ModeManager {
 public:
  explicit ModeManager(Reporter &reporter) : reporter_(reporter) {}

  void addSensor(PresenceSensor &sensor) { sensors_.push_back(&sensor); }
  void addMode(Mode &mode) { modes_.push_back(&mode); }  // first one is active at boot

  void begin() {
    for (PresenceSensor *sensor : sensors_) sensor->begin();
    activate(0);
  }
  void update(uint32_t now) {
    for (PresenceSensor *sensor : sensors_) {
      if (sensor->poll(now)) reporter_.sensorChanged(*sensor);
    }
    modes_[current_]->update(now);
  }
  void nextMode() { activate((current_ + 1) % modes_.size()); }

 private:
  void activate(size_t index) {
    current_ = index;
    modes_[current_]->enter();
    reporter_.modeChanged(*modes_[current_]);
  }

  Reporter &reporter_;
  std::vector<PresenceSensor *> sensors_;
  std::vector<Mode *> modes_;
  size_t current_ = 0;
};
