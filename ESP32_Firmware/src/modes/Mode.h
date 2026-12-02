#pragma once

#include <stdint.h>

#include "sensors/PresenceSensor.h"

// One way of interpreting the sensors (gate counter, parking monitor, ...).
// Only the active mode runs; it reads its sensors in update().
class Mode {
 public:
  virtual ~Mode() = default;

  virtual const char *name() const = 0;
  virtual void enter() {}  // called each time the mode becomes active
  virtual void update(uint32_t /*now*/) {}  // every loop() while active
};
