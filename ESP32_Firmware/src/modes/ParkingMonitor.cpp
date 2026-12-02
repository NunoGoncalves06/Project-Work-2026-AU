#include "modes/ParkingMonitor.h"

void ParkingMonitor::addSpot(const char *id, uint32_t deviceNum, const PresenceSensor &sensor) {
  spots_.push_back({id, deviceNum, &sensor, -1});
}

// Announce every spot again so listeners start from the current state.
void ParkingMonitor::enter() {
  for (Spot &spot : spots_) spot.reported = -1;
}

void ParkingMonitor::update(uint32_t now) {
  for (Spot &spot : spots_) {
    bool occupied = spot.sensor->active();
    bool settled = now - spot.sensor->changedAtMs() >= settleMs_;
    if (occupied == spot.reported || !settled) continue;
    spot.reported = occupied;
    reporter_.spotChanged({spot.id, spot.deviceNum, occupied});
  }
}
