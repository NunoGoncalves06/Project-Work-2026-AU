// Composition root: creates the objects and wires them together.
// No logic lives here.
#include <Arduino.h>

#include "config.h"
#include "input/Button.h"
#include "modes/GateCounter.h"
#include "modes/ModeManager.h"
#include "modes/ParkingMonitor.h"
#include "net/MqttClient.h"
#include "net/WifiConnection.h"
#include "reporting/MqttReporter.h"
#include "reporting/SerialLogger.h"
#include "secrets.h"
#include "sensors/DigitalSensor.h"
#include "ui/StatusLed.h"

// Outputs: everything the modes report goes to all of these.
static WifiConnection wifi;
// Broker settings come from secrets.h; these defaults suit the local Mosquitto.
#ifndef MQTT_USERNAME
#define MQTT_USERNAME nullptr  // anonymous
#define MQTT_PASSWORD nullptr
#endif
#ifndef MQTT_RETAIN_ALLOWED
#define MQTT_RETAIN_ALLOWED 1  // 0: no retain, no status/mode topics (cloud broker)
#endif
static MqttClient mqtt(wifi, MQTT_BROKER_URI, DEVICE_ID, MQTT_USERNAME, MQTT_PASSWORD,
                       MQTT_RETAIN_ALLOWED ? TOPIC_STATUS : nullptr);
static MqttReporter mqttReporter(mqtt, MQTT_RETAIN_ALLOWED);
static SerialLogger logger;
static ReporterList reporters;

// Inputs and counting logic.
static DigitalSensor streetSensor("street", STREET_SENSOR_PIN, STREET_ACTIVE_LEVEL, SENSOR_DEBOUNCE_MS);
static DigitalSensor lotSensor("lot", LOT_SENSOR_PIN, LOT_ACTIVE_LEVEL, SENSOR_DEBOUNCE_MS);
static Button button(BUTTON_PIN, BUTTON_DEBOUNCE_US);
static GateCounter gate(GATE_ID, GATE_NUM, streetSensor, lotSensor, GATE_TIMEOUT_MS, reporters);
static ParkingMonitor parking(SPOT_SETTLE_MS, reporters);
static ModeManager modes(reporters);
static StatusLed led(LED_PIN, parking);

void setup() {
  Serial.begin(115200);

  reporters.add(mqttReporter);
  reporters.add(logger);
  reporters.add(led);
  mqtt.addListener(mqttReporter);

  parking.addSpot(SPOT_1_ID, SPOT_1_NUM, streetSensor);
  parking.addSpot(SPOT_2_ID, SPOT_2_NUM, lotSensor);
  modes.addSensor(streetSensor);
  modes.addSensor(lotSensor);
  modes.addMode(gate);  // first mode is active at boot
  modes.addMode(parking);

  button.begin();
  led.begin();
  wifi.begin(WIFI_SSID, WIFI_PASSWORD);
  modes.begin();
}

void loop() {
  uint32_t now = millis();
  wifi.poll();
  mqtt.poll();
  if (button.poll()) modes.nextMode();
  modes.update(now);
}
