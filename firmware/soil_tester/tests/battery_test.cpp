#include "battery_status.h"

#ifdef MIKIKO_HOST_FREESTANDING
#define TEST_MAIN extern "C" int mainCRTStartup()
#else
#define TEST_MAIN int main()
#endif

TEST_MAIN {
  // User's 3012 / 7501 divider differs from a generic 30k / 7.5k module.
  if (batteryMillivolts(750, 30100, 7500, 1000000) != 3760) return 1;
  if (batteryMillivolts(750, 30000, 7500, 1000000) != 3750) return 2;
  if (batteryMillivolts(838, 30100, 7500, 1000000) != 4201) return 3;
  if (batteryMillivolts(750, 30100, 7500, 1050000) != 3948) return 4;
  if (batteryMillivolts(750, 30100, 0, 1000000) != 0) return 5;
  if (batteryState(0, 3500, 3300) != BatteryState::Unreadable ||
      batteryState(1999, 3500, 3300) != BatteryState::Unreadable) return 6;
  if (batteryState(3300, 3500, 3300) != BatteryState::Critical ||
      batteryState(3301, 3500, 3300) != BatteryState::Low ||
      batteryState(3500, 3500, 3300) != BatteryState::Low ||
      batteryState(3501, 3500, 3300) != BatteryState::Normal) return 7;
  if (batteryState(4251, 3500, 3300) != BatteryState::CheckVoltage) return 8;
  BatteryReading value;
  if (value.valid()) return 9;
  value.enabled = true;
  if (value.valid()) return 10;
  value.state = BatteryState::CheckVoltage;
  if (value.valid()) return 11;
  value.state = BatteryState::Low;
  if (!value.valid()) return 12;
  // Observed board/reference pair: ADC 664 mV -> 3270 mV after correction.
  if (batteryMillivolts(664, 30100, 7500, 982277) != 3270) return 13;
  if (batteryState(3270, 3500, 3300) != BatteryState::Critical) return 14;
  return 0;
}
