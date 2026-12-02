#pragma once

#include "sensors/PresenceSensor.h"

// A sensor with a digital output pin (e.g. an IR obstacle module).
class DigitalSensor : public PresenceSensor {
 public:
  DigitalSensor(const char *name, uint8_t pin, uint8_t activeLevel, uint32_t debounceMs);

  void begin() override;
  bool poll(uint32_t now) override;

 private:
  uint8_t pin_;
  uint8_t activeLevel_;
  uint32_t debounceMs_;
  bool lastRaw_ = false;
  uint32_t rawChangedMs_ = 0;
};
