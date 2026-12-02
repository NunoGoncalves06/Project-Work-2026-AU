#include "net/MqttClient.h"

#include <Arduino.h>
#include <esp_crt_bundle.h>

void MqttClient::poll() {
  if (!client_ && wifi_.connected()) start();
  if (!justConnected_) return;
  justConnected_ = false;
  notify([](ConnectionListener &l) { l.onConnected(); });
}

bool MqttClient::publish(const char *topic, const char *payload, bool retain) {
  if (!connected_) {
    Serial.printf("offline, not sent: %s %s\n", topic, payload);
    return false;
  }
  int msgId = esp_mqtt_client_publish(client_, topic, payload, 0, 1, retain);
  Serial.printf("MQTT tx msg %d: %s %s\n", msgId, topic, payload);
  return msgId >= 0;
}

void MqttClient::start() {
  esp_mqtt_client_config_t cfg = {};
  cfg.broker.address.uri = uri_;
  cfg.broker.verification.crt_bundle_attach = esp_crt_bundle_attach;  // TLS only
  cfg.credentials.client_id = clientId_;
  cfg.credentials.username = username_;
  cfg.credentials.authentication.password = password_;
  if (statusTopic_) {
    cfg.session.last_will.topic = statusTopic_;  // broker publishes this if we vanish
    cfg.session.last_will.msg = "offline";
    cfg.session.last_will.qos = 1;
    cfg.session.last_will.retain = 1;
  }
  client_ = esp_mqtt_client_init(&cfg);
  esp_mqtt_client_register_event(client_, MQTT_EVENT_ANY, onEvent, this);
  esp_mqtt_client_start(client_);  // reconnects on its own after drops
}

// Runs in the esp-mqtt task, not in loop().
void MqttClient::onEvent(void *arg, esp_event_base_t, int32_t eventId, void *eventData) {
  MqttClient *self = static_cast<MqttClient *>(arg);
  esp_mqtt_event_handle_t event = static_cast<esp_mqtt_event_handle_t>(eventData);
  switch (static_cast<esp_mqtt_event_id_t>(eventId)) {
    case MQTT_EVENT_CONNECTED:
      self->connected_ = true;
      self->justConnected_ = true;
      Serial.println("MQTT connected");
      if (self->statusTopic_)
        esp_mqtt_client_publish(self->client_, self->statusTopic_, "online", 0, 1, 1);
      break;
    case MQTT_EVENT_DISCONNECTED:
      self->connected_ = false;
      Serial.println("MQTT disconnected");
      break;
    case MQTT_EVENT_PUBLISHED:
      Serial.printf("MQTT ack for msg %d\n", event->msg_id);
      break;
    case MQTT_EVENT_ERROR:
      Serial.println("MQTT error (broker unreachable?)");
      break;
    default:
      break;
  }
}
