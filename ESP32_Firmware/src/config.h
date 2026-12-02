#pragma once

// Pins
#define LED_PIN 2  // on = parking mode, off = gate mode
#define STREET_SENSOR_PIN 18  // gate: street side / parking: spot A1
#define LOT_SENSOR_PIN 19     // gate: lot side    / parking: spot A2
#define BUTTON_PIN 23

// Pin level when the sensor detects something (IR obstacle modules pull low).
#define STREET_ACTIVE_LEVEL LOW
#define LOT_ACTIVE_LEVEL LOW

// Timing
#define BUTTON_DEBOUNCE_US 20000  // 20 ms
#define SENSOR_DEBOUNCE_MS 50     // ignore sensor glitches shorter than this
#define GATE_TIMEOUT_MS 3000      // max time between first and second sensor
#define SPOT_SETTLE_MS 1000       // spot must be stable this long before reporting

// Mockup IDs; the back-end will map these to real locations later.
#define DEVICE_ID "demo-01"  // the board itself (status, mode)
#define GATE_ID "gate-01"
#define SPOT_1_ID "spot-A1"
#define SPOT_2_ID "spot-A2"

// Integer device_id sent in message payloads.
#define SPOT_1_NUM 1
#define SPOT_2_NUM 2
#define GATE_NUM 1

#define TOPIC_ROOT "carcounter"
