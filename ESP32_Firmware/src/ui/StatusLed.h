#pragma once

#include <Arduino.h>

#include "reporting/Reporter.h"

// LED is lit while `litMode` is the active mode.
class StatusLed : public Reporter {
 public:
  StatusLed(uint8_t pin, const Mode &litMode) : pin_(pin), litMode_(litMode) {}

  void begin() { pinMode(pin_, OUTPUT); }
  void modeChanged(const Mode &mode) override { digitalWrite(pin_, &mode == &litMode_); }

 private:
  uint8_t pin_;
  const Mode &litMode_;
};
