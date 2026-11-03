#include "config.h"
#include "debounced_button.h"
#include "soil_values.h"

// Windows NDK LLVM can run these pure-logic checks without a C runtime.
#ifdef MIKIKO_HOST_FREESTANDING
extern "C" {
int _fltused = 0;
}
#define TEST_MAIN extern "C" int mainCRTStartup()
#else
#define TEST_MAIN int main()
#endif

bool near(float actual, float expected) {
  return actual > expected - 0.002f && actual < expected + 0.002f;
}

TEST_MAIN {
  DebouncedButton button(40);
  button.reset(false, 0);
  if (button.update(false, 40)) return 1;
  if (button.update(true, 41) || button.update(false, 45) ||
      button.update(true, 50) || button.update(true, 89)) return 2;
  if (!button.update(true, 90)) return 3;
  if (button.update(true, 100) || button.update(true, 10000)) return 4;
  if (button.update(false, 10001) || button.update(false, 10041) ||
      button.update(true, 10042) || !button.update(true, 10082)) return 5;

  button.reset(true, 20000);
  if (button.update(true, 20100) || button.update(false, 20101) ||
      button.update(false, 20141) || button.update(true, 20142) ||
      !button.update(true, 20182)) return 6;

  button.reset(false, 0xFFFFFFF0UL);
  if (button.update(false, 0x18) || button.update(true, 0x20) ||
      !button.update(true, 0x48) || button.update(true, 0x100)) return 7;

  if (!near(soilTemperatureC(253, 0.1f), 25.3f)) return 8;
  if (!near(soilTemperatureC(0xFF9B, 0.1f), -10.1f)) return 9;
  if (!near(soilTemperatureC(0xFFFF, 0.1f), -0.1f) ||
      !near(soilTemperatureC(0, 0.1f), 0.0f)) return 10;

#ifdef MIKIKO_TEST_SCATTERED
  if (config::kFullBlock || config::kRegisters[0] != 0x001E ||
      config::kRegisters[3] != 0x0012 || config::kRegisters[6] != 0x0006 ||
      !near(650 * config::kPhPerCount, 6.5f)) return 11;
#else
  if (!config::kFullBlock || config::kRegisters[0] != 4 ||
      config::kRegisters[3] != 0 || config::kRegisters[6] != 3 ||
      !near(65 * config::kPhPerCount, 6.5f)) return 11;
#endif
  if (config::kProfileVerified || !config::kReadFullSensor ||
      config::kRxPin != 4 || config::kTxPin != 5 ||
      config::kDirectionPin != 6 || config::kButtonPin != 7) return 12;
  if (!config::kTftEnabled || config::kTftSckPin != 20 ||
      config::kTftMosiPin != 21 || config::kTftCsPin != 10 ||
      config::kTftDcPin != 3 || config::kTftRstPin != -1 ||
      config::kJoystickXPin != 0 || config::kJoystickYPin != 1 ||
      config::kTftRotation != 1 || !config::pinsAreDistinct(config::kAssignedPins, 11))
    return 13;
  return 0;
}
