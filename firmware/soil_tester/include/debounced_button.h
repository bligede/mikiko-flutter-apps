#pragma once

#include <stdint.h>

// Emits one event per press. After reset, a stable release is required first.
// All elapsed-time arithmetic is unsigned, including across millis() rollover.
class DebouncedButton {
 public:
  explicit DebouncedButton(uint32_t debounceMs) : debounceMs_(debounceMs) {}

  void reset(bool pressed, uint32_t now) {
    rawPressed_ = pressed;
    changedAt_ = now;
    armed_ = false;
  }

  bool update(bool pressed, uint32_t now) {
    if (pressed != rawPressed_) {
      rawPressed_ = pressed;
      changedAt_ = now;
    }
    if (static_cast<uint32_t>(now - changedAt_) < debounceMs_) {
      return false;
    }
    if (!pressed) {
      armed_ = true;
      return false;
    }
    if (armed_) {
      armed_ = false;
      return true;
    }
    return false;
  }

 private:
  const uint32_t debounceMs_;
  uint32_t changedAt_ = 0;
  bool rawPressed_ = false;
  bool armed_ = false;
};
