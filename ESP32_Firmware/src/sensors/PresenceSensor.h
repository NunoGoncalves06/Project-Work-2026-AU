#pragma once

#include <stdint.h>

// Anything that can tell whether something is in front of it (IR,
// ultrasonic, ...). Modes depend on this, never on a concrete sensor.
// A sensor only holds state; ModeManager polls it every loop().
class PresenceSensor {
 public:
  explicit PresenceSensor(const char *name) : name_(name) {}
  virtual ~PresenceSensor() = default;

  virtual void begin() {}
  // Reads the hardware. Returns true when active() changed.
  virtual bool poll(uint32_t now) = 0;

  const char *name() const { return name_; }
  bool active() const { return active_; }
  uint32_t changedAtMs() const { return changedAtMs_; }

 protected:
  // Subclasses pass their filtered reading; returns true on a real change.
  bool report(bool active, uint32_t now) {
    if (active == active_) return false;
    active_ = active;
    changedAtMs_ = now;
    return true;
  }

 private:
  const char *name_;
  bool active_ = false;
  uint32_t changedAtMs_ = 0;
};
