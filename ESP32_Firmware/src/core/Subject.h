#pragma once

#include <vector>

// Observer pattern: a Subject keeps a list of listeners and tells all of them
// when something happens. Listener is an interface such as SensorListener.
template <typename Listener>
class Subject {
 public:
  void addListener(Listener &listener) { listeners_.push_back(&listener); }

 protected:
  // Calls `fn(listener)` for every registered listener.
  template <typename Fn>
  void notify(Fn fn) {
    for (Listener *listener : listeners_) fn(*listener);
  }

 private:
  std::vector<Listener *> listeners_;
};
