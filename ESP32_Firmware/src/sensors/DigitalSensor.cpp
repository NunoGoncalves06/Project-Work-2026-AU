#include "sensors/DigitalSensor.h"

#include <Arduino.h>

DigitalSensor::DigitalSensor(const char *name, uint8_t pin, uint8_t activeLevel,
                             uint32_t debounceMs)
    : PresenceSensor(name), pin_(pin), activeLevel_(activeLevel), debounceMs_(debounceMs) {}

void DigitalSensor::begin() { pinMode(pin_, INPUT); }

bool DigitalSensor::poll(uint32_t now) {
  bool raw = digitalRead(pin_) == activeLevel_;
  if (raw != lastRaw_) {
    lastRaw_ = raw;
    rawChangedMs_ = now;
  }
  return now - rawChangedMs_ >= debounceMs_ && report(raw, now);
}
