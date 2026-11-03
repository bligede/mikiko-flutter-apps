#pragma once

#include <stdint.h>

// Voltage bands for an ordinary 1S Li-ion cell. Not a fuel gauge or protection.
enum class BatteryState : uint8_t { Unreadable, Normal, Low, Critical, CheckVoltage };

struct BatteryReading {
  bool enabled = false;
  uint32_t adcMv = 0;
  uint32_t millivolts = 0;
  BatteryState state = BatteryState::Unreadable;
  bool valid() const {
    return enabled && state != BatteryState::Unreadable && state != BatteryState::CheckVoltage;
  }
};

inline uint32_t batteryMillivolts(uint32_t adcMv, uint32_t upperOhms,
                                 uint32_t lowerOhms, uint32_t calibrationPpm) {
  if (lowerOhms == 0) return 0;
  const uint64_t denominator = static_cast<uint64_t>(lowerOhms) * 1000000ULL;
  const uint64_t numerator = static_cast<uint64_t>(adcMv) *
      (static_cast<uint64_t>(upperOhms) + lowerOhms) * calibrationPpm;
  return static_cast<uint32_t>((numerator + denominator / 2) / denominator);
}

inline BatteryState batteryState(uint32_t mv, uint32_t lowMv, uint32_t criticalMv) {
  if (mv < 2000) return BatteryState::Unreadable;
  if (mv > 4250) return BatteryState::CheckVoltage;
  if (mv <= criticalMv) return BatteryState::Critical;
  if (mv <= lowMv) return BatteryState::Low;
  return BatteryState::Normal;
}

inline const char* batteryStateName(BatteryState state) {
  switch (state) {
    case BatteryState::Normal: return "normal";
    case BatteryState::Low: return "low";
    case BatteryState::Critical: return "critical";
    case BatteryState::CheckVoltage: return "check_voltage";
    default: return "unreadable";
  }
}

inline const char* batteryStateLabel(BatteryState state) {
  switch (state) {
    case BatteryState::Normal: return "NORMAL";
    case BatteryState::Low: return "RENDAH";
    case BatteryState::Critical: return "KRITIS";
    case BatteryState::CheckVoltage: return "CEK TEGANGAN";
    default: return "CEK SENSOR";
  }
}
