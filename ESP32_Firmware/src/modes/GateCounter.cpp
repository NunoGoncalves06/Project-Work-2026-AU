#include "modes/GateCounter.h"

GateCounter::GateCounter(const char *id, uint32_t deviceNum, const PresenceSensor &outer,
                         const PresenceSensor &inner, uint32_t timeoutMs, Reporter &reporter)
    : id_(id),
      deviceNum_(deviceNum),
      outer_(outer),
      inner_(inner),
      timeoutMs_(timeoutMs),
      reporter_(reporter) {}

// Don't count a car that is already in front of a sensor when the mode starts.
void GateCounter::enter() {
  state_ = State::WaitClear;
  outerWasActive_ = outer_.active();
  innerWasActive_ = inner_.active();
}

void GateCounter::update(uint32_t now) {
  // Only the moment a sensor triggers matters. Street side first, so a car
  // that hits both in the same loop still counts as entering.
  if (outer_.active() && !outerWasActive_) onTriggered(outer_);
  if (inner_.active() && !innerWasActive_) onTriggered(inner_);
  outerWasActive_ = outer_.active();
  innerWasActive_ = inner_.active();

  bool waitingForSecond = state_ == State::Entering || state_ == State::Exiting;
  if (waitingForSecond && now - startedAtMs_ >= timeoutMs_) {
    state_ = State::WaitClear;  // second sensor never triggered: not a car
  }
  // One car at a time: wait until both sensors are clear.
  if (state_ == State::WaitClear && !outer_.active() && !inner_.active()) {
    state_ = State::Idle;
  }
}

void GateCounter::onTriggered(const PresenceSensor &sensor) {
  bool isOuter = &sensor == &outer_;
  bool isInner = &sensor == &inner_;

  if (state_ == State::Idle) {
    if (isOuter) {
      state_ = State::Entering;
    } else if (isInner) {
      state_ = State::Exiting;
    } else {
      return;
    }
    startedAtMs_ = sensor.changedAtMs();
  } else if (state_ == State::Entering && isInner) {
    count(Direction::Enter);
  } else if (state_ == State::Exiting && isOuter) {
    count(Direction::Exit);
  }
}

void GateCounter::count(Direction direction) {
  if (direction == Direction::Enter) {
    enterTotal_++;
  } else {
    exitTotal_++;
  }
  state_ = State::WaitClear;
  reporter_.carPassed({id_, deviceNum_, direction, enterTotal_, exitTotal_});
}
