#pragma once

#include <esp_timer.h>
#include <stdint.h>

// Active-low push button, debounced with an interrupt + one-shot timer.
class Button {
 public:
  Button(uint8_t pin, uint32_t debounceUs) : pin_(pin), debounceUs_(debounceUs) {}

  void begin();
  bool poll();  // true once per press; call from loop()

 private:
  static void onEdge(void *arg);
  static void onSettled(void *arg);

  uint8_t pin_;
  uint32_t debounceUs_;
  esp_timer_handle_t timer_ = nullptr;
  volatile bool down_ = false;     // debounced, written by the timer task
  volatile bool pressed_ = false;  // set by the timer task, cleared by poll()
};
