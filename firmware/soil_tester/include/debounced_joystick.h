#pragma once

#include <stdint.h>

enum class JoystickDirection : uint8_t { None, Left, Right, Up, Down };

// Millivolt thresholds work with the C3's ADC range even when 3.3 V clips the
// ADC at an extreme. One event per tilt; a stable center must re-arm the input.
class DebouncedJoystick {
 public:
  DebouncedJoystick(int enterMv, int releaseMv, uint32_t debounceMs,
                    bool invertX = false, bool invertY = false)
      : enterMv_(enterMv), releaseMv_(releaseMv), debounceMs_(debounceMs),
        invertX_(invertX), invertY_(invertY) {}

  void calibrate(int xMv, int yMv) {
    // Holding the stick at an extreme during boot must not redefine neutral.
    centerX_ = xMv >= 1350 && xMv <= 1950 ? xMv : 1650;
    centerY_ = yMv >= 1350 && yMv <= 1950 ? yMv : 1650;
  }

  void reset(uint32_t now) {
    armed_ = false;
    centered_ = false;
    candidate_ = JoystickDirection::None;
    changedAt_ = now;
  }

  int centerX() const { return centerX_; }
  int centerY() const { return centerY_; }

  JoystickDirection update(int xMv, int yMv, uint32_t now) {
    int dx = xMv - centerX_;
    int dy = yMv - centerY_;
    if (invertX_) dx = -dx;
    if (invertY_) dy = -dy;
    const int ax = dx < 0 ? -dx : dx;
    const int ay = dy < 0 ? -dy : dy;

    if (!armed_) {
      if (ax > releaseMv_ || ay > releaseMv_) {
        centered_ = false;
      } else if (!centered_) {
        centered_ = true;
        changedAt_ = now;
      } else if (static_cast<uint32_t>(now - changedAt_) >= debounceMs_) {
        armed_ = true;
        candidate_ = JoystickDirection::None;
      }
      return JoystickDirection::None;
    }

    JoystickDirection direction = JoystickDirection::None;
    if (ax >= enterMv_ || ay >= enterMv_) {
      direction = ax >= ay ? (dx < 0 ? JoystickDirection::Left : JoystickDirection::Right)
                           : (dy < 0 ? JoystickDirection::Up : JoystickDirection::Down);
    }
    if (direction != candidate_) {
      candidate_ = direction;
      changedAt_ = now;
    }
    if (direction != JoystickDirection::None &&
        static_cast<uint32_t>(now - changedAt_) >= debounceMs_) {
      reset(now);
      return direction;
    }
    return JoystickDirection::None;
  }

 private:
  const int enterMv_;
  const int releaseMv_;
  const uint32_t debounceMs_;
  const bool invertX_;
  const bool invertY_;
  int centerX_ = 1650;
  int centerY_ = 1650;
  uint32_t changedAt_ = 0;
  JoystickDirection candidate_ = JoystickDirection::None;
  bool armed_ = false;
  bool centered_ = false;
};
