#pragma once

#include <mqtt_client.h>

#include "core/Subject.h"
#include "net/WifiConnection.h"

class ConnectionListener {
 public:
  virtual ~ConnectionListener() = default;
  virtual void onConnected() = 0;
};

// Wraps esp-mqtt (QoS 1 capable). Publishes `online` / Last Will `offline`
// on statusTopic (skipped when it is nullptr) and tells listeners when a
// (re)connection happens. mqtts:// URIs are verified against the built-in
// CA bundle. username/password may be nullptr for an anonymous broker.
class MqttClient : public Subject<ConnectionListener> {
 public:
  MqttClient(const WifiConnection &wifi, const char *uri, const char *clientId,
             const char *username, const char *password, const char *statusTopic)
      : wifi_(wifi), uri_(uri), clientId_(clientId), username_(username),
        password_(password), statusTopic_(statusTopic) {}

  void poll();  // starts once WiFi is up; delivers connect events in loop() context
  bool publish(const char *topic, const char *payload, bool retain);

 private:
  void start();
  static void onEvent(void *arg, esp_event_base_t, int32_t eventId, void *eventData);

  const WifiConnection &wifi_;
  const char *uri_;
  const char *clientId_;
  const char *username_;
  const char *password_;
  const char *statusTopic_;
  esp_mqtt_client_handle_t client_ = nullptr;
  volatile bool connected_ = false;      // written by the esp-mqtt task
  volatile bool justConnected_ = false;  // set by the esp-mqtt task, cleared by poll()
};
