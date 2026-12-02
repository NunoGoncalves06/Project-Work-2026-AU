#pragma once

#include "modes/Mode.h"
#include "reporting/Reporter.h"

// Parking-lot entrance: the sensor that triggers first gives the direction.
// outer (street side) then inner = enter; inner then outer = exit.
class GateCounter : public Mode {
 public:
  GateCounter(const char *id, uint32_t deviceNum, const PresenceSensor &outer,
              const PresenceSensor &inner, uint32_t timeoutMs, Reporter &reporter);

  const char *name() const override { return "gate"; }
  void enter() override;
  void update(uint32_t now) override;

 private:
  enum class State { Idle, Entering, Exiting, WaitClear };

  void onTriggered(const PresenceSensor &sensor);
  void count(Direction direction);

  const char *id_;
  uint32_t deviceNum_;
  const PresenceSensor &outer_;
  const PresenceSensor &inner_;
  uint32_t timeoutMs_;
  Reporter &reporter_;
  State state_ = State::WaitClear;
  uint32_t startedAtMs_ = 0;
  bool outerWasActive_ = false;  // for spotting the moment a sensor triggers
  bool innerWasActive_ = false;
  uint32_t enterTotal_ = 0;
  uint32_t exitTotal_ = 0;
};
