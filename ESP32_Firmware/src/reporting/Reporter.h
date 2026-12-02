#pragma once

#include <stdint.h>

#include <vector>

class Mode;
class PresenceSensor;

enum class Direction { Enter, Exit };

struct GateEvent {
  const char *gateId;
  uint32_t deviceNum;
  Direction direction;
  uint32_t enterTotal;  // running totals let the back-end recover lost events
  uint32_t exitTotal;
};

struct SpotEvent {
  const char *spotId;
  uint32_t deviceNum;
  bool occupied;
};

// Everything the counter tells the outside world. Each output (MQTT, Serial,
// LED, a future LoRaWAN) overrides only the reports it cares about.
// All calls happen in loop() context.
class Reporter {
 public:
  virtual ~Reporter() = default;
  virtual void sensorChanged(const PresenceSensor &) {}
  virtual void modeChanged(const Mode &) {}
  virtual void carPassed(const GateEvent &) {}
  virtual void spotChanged(const SpotEvent &) {}
};

// Passes every report on to all added reporters.
class ReporterList : public Reporter {
 public:
  void add(Reporter &reporter) { reporters_.push_back(&reporter); }

  void sensorChanged(const PresenceSensor &s) override { each([&](Reporter &r) { r.sensorChanged(s); }); }
  void modeChanged(const Mode &m) override { each([&](Reporter &r) { r.modeChanged(m); }); }
  void carPassed(const GateEvent &e) override { each([&](Reporter &r) { r.carPassed(e); }); }
  void spotChanged(const SpotEvent &e) override { each([&](Reporter &r) { r.spotChanged(e); }); }

 private:
  template <typename Fn>
  void each(Fn fn) {
    for (Reporter *r : reporters_) fn(*r);
  }
  std::vector<Reporter *> reporters_;
};
