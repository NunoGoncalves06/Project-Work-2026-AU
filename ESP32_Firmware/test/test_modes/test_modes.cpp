// Unit tests for the counting rules (gate + parking), run on the PC:
//   pio test -e native
//
// Tests only talk to the Rig below. When the firmware's wiring changes, only
// the Rig changes; the tests stay the same and prove the behaviour didn't.
#include <unity.h>

#include <string>
#include <vector>

#include "modes/GateCounter.h"
#include "modes/ModeManager.h"
#include "modes/ParkingMonitor.h"

static const uint32_t TIMEOUT_MS = 3000;
static const uint32_t SETTLE_MS = 1000;

// ---------------------------------------------------------------- test rig

// A sensor whose state the test sets directly.
class FakeSensor : public PresenceSensor {
 public:
  using PresenceSensor::PresenceSensor;
  bool poll(uint32_t now) override { return report(next_, now); }
  void set(bool active) { next_ = active; }

 private:
  bool next_ = false;
};

struct Spot {
  std::string id;
  bool occupied;
};

// Builds the modes like main.cpp does and records everything they report.
class Rig : public Reporter {
 public:
  Rig() {
    parking.addSpot("spot-A1", 1, street);
    parking.addSpot("spot-A2", 2, lot);
    modes.addSensor(street);
    modes.addSensor(lot);
    modes.addMode(gate);  // boots in gate mode
    modes.addMode(parking);
    modes.begin();
  }

  // Set both sensors at time `now`, then let the active mode run.
  void step(uint32_t now, bool streetActive, bool lotActive) {
    street.set(streetActive);
    lot.set(lotActive);
    modes.update(now);
  }

  void pressButton() { modes.nextMode(); }

  int enters = 0, exits = 0;
  uint32_t enterTotal = 0, exitTotal = 0;
  std::vector<Spot> spots;

 private:
  void carPassed(const GateEvent &e) override {
    (e.direction == Direction::Enter ? enters : exits)++;
    enterTotal = e.enterTotal;
    exitTotal = e.exitTotal;
  }
  void spotChanged(const SpotEvent &e) override { spots.push_back({e.spotId, e.occupied}); }

  FakeSensor street{"street"};
  FakeSensor lot{"lot"};
  GateCounter gate{"gate-01", 1, street, lot, TIMEOUT_MS, *this};
  ParkingMonitor parking{SETTLE_MS, *this};
  ModeManager modes{*this};
};

// ------------------------------------------------------------- gate mode

void test_street_then_lot_is_enter() {
  Rig r;
  r.step(0, false, false);
  r.step(100, true, false);
  r.step(300, true, true);
  TEST_ASSERT_EQUAL(1, r.enters);
  TEST_ASSERT_EQUAL(0, r.exits);
}

void test_lot_then_street_is_exit() {
  Rig r;
  r.step(0, false, false);
  r.step(100, false, true);
  r.step(300, true, true);
  TEST_ASSERT_EQUAL(0, r.enters);
  TEST_ASSERT_EQUAL(1, r.exits);
}

void test_second_sensor_after_timeout_counts_nothing() {
  Rig r;
  r.step(0, false, false);
  r.step(100, true, false);
  r.step(100 + TIMEOUT_MS, true, false);  // timeout passes
  r.step(3500, true, true);
  TEST_ASSERT_EQUAL(0, r.enters + r.exits);
}

void test_car_present_when_gate_mode_starts_is_not_counted() {
  Rig r;
  r.step(0, true, false);  // something already in front of the street sensor
  r.step(100, true, true);
  TEST_ASSERT_EQUAL(0, r.enters + r.exits);
  r.step(200, false, false);  // cleared: next car counts normally
  r.step(300, true, false);
  r.step(400, true, true);
  TEST_ASSERT_EQUAL(1, r.enters);
}

void test_next_crossing_waits_until_both_sensors_clear() {
  Rig r;
  r.step(0, false, false);
  r.step(100, true, false);
  r.step(200, true, true);   // enter
  r.step(300, false, true);  // street clears, lot still blocked
  r.step(400, true, true);   // street again: ignored, lot never cleared
  TEST_ASSERT_EQUAL(1, r.enters);
  TEST_ASSERT_EQUAL(0, r.exits);
}

void test_running_totals() {
  Rig r;
  r.step(0, false, false);
  for (uint32_t t = 1000; t <= 2000; t += 1000) {  // two enters
    r.step(t, true, false);
    r.step(t + 100, true, true);
    r.step(t + 200, false, false);
  }
  r.step(3000, false, true);  // one exit
  r.step(3100, true, true);
  TEST_ASSERT_EQUAL(2, r.enterTotal);
  TEST_ASSERT_EQUAL(1, r.exitTotal);
}

// ---------------------------------------------------------- parking mode

void test_parking_announces_every_spot_on_start() {
  Rig r;
  r.pressButton();  // -> parking
  r.step(SETTLE_MS, false, false);
  TEST_ASSERT_EQUAL(2, r.spots.size());
  TEST_ASSERT_EQUAL_STRING("spot-A1", r.spots[0].id.c_str());
  TEST_ASSERT_FALSE(r.spots[0].occupied);
  TEST_ASSERT_EQUAL_STRING("spot-A2", r.spots[1].id.c_str());
}

void test_spot_change_reported_only_after_settle() {
  Rig r;
  r.pressButton();
  r.step(1000, false, false);
  r.spots.clear();
  r.step(2000, false, true);
  r.step(2000 + SETTLE_MS - 1, false, true);
  TEST_ASSERT_EQUAL(0, r.spots.size());
  r.step(2000 + SETTLE_MS, false, true);
  TEST_ASSERT_EQUAL(1, r.spots.size());
  TEST_ASSERT_EQUAL_STRING("spot-A2", r.spots[0].id.c_str());
  TEST_ASSERT_TRUE(r.spots[0].occupied);
}

void test_short_flicker_is_not_reported() {
  Rig r;
  r.pressButton();
  r.step(1000, false, false);
  r.spots.clear();
  r.step(2000, true, false);
  r.step(2500, false, false);  // gone again before settling
  r.step(5000, false, false);
  TEST_ASSERT_EQUAL(0, r.spots.size());
}

void test_spots_announced_again_when_parking_mode_restarts() {
  Rig r;
  r.pressButton();
  r.step(1000, false, false);
  r.pressButton();  // -> gate
  r.pressButton();  // -> parking
  r.spots.clear();
  r.step(2000, false, false);
  TEST_ASSERT_EQUAL(2, r.spots.size());
}

void setUp() {}
void tearDown() {}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_street_then_lot_is_enter);
  RUN_TEST(test_lot_then_street_is_exit);
  RUN_TEST(test_second_sensor_after_timeout_counts_nothing);
  RUN_TEST(test_car_present_when_gate_mode_starts_is_not_counted);
  RUN_TEST(test_next_crossing_waits_until_both_sensors_clear);
  RUN_TEST(test_running_totals);
  RUN_TEST(test_parking_announces_every_spot_on_start);
  RUN_TEST(test_spot_change_reported_only_after_settle);
  RUN_TEST(test_short_flicker_is_not_reported);
  RUN_TEST(test_spots_announced_again_when_parking_mode_restarts);
  return UNITY_END();
}
