#include "input/Button.h"

#include <Arduino.h>

void Button::begin() {
  pinMode(pin_, INPUT_PULLUP);
  const esp_timer_create_args_t args = {
      .callback = onSettled,
      .arg = this,
      .dispatch_method = ESP_TIMER_TASK,
      .name = "button",
  };
  esp_timer_create(&args, &timer_);
  attachInterruptArg(digitalPinToInterrupt(pin_), onEdge, this, CHANGE);
}

bool Button::poll() {
  if (!pressed_) return false;
  pressed_ = false;
  return true;
}

// ISR: every edge restarts the timer, so bounces keep pushing the timeout back.
void IRAM_ATTR Button::onEdge(void *arg) {
  Button *button = static_cast<Button *>(arg);
  esp_timer_stop(button->timer_);
  esp_timer_start_once(button->timer_, button->debounceUs_);
}

// Runs in the esp_timer task once the pin has been quiet for debounceUs_.
void Button::onSettled(void *arg) {
  Button *button = static_cast<Button *>(arg);
  bool down = digitalRead(button->pin_) == LOW;
  if (down == button->down_) return;
  button->down_ = down;
  if (down) button->pressed_ = true;
}
