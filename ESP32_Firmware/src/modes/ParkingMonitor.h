#pragma once

#include <vector>

#include "modes/Mode.h"
#include "reporting/Reporter.h"

// Open-area lot: one sensor per parking spot reports occupied / free.
class ParkingMonitor : public Mode {
 public:
  ParkingMonitor(uint32_t settleMs, Reporter &reporter) : settleMs_(settleMs), reporter_(reporter) {}

  void addSpot(const char *id, uint32_t deviceNum, const PresenceSensor &sensor);

  const char *name() const override { return "parking"; }
  void enter() override;
  void update(uint32_t now) override;

 private:
  struct Spot {
    const char *id;
    uint32_t deviceNum;
    const PresenceSensor *sensor;
    int8_t reported;  // last announced state, -1 = not announced yet
  };

  std::vector<Spot> spots_;
  uint32_t settleMs_;
  Reporter &reporter_;
};
