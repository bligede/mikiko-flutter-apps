#include "debounced_joystick.h"
#include "ui_navigation.h"

#ifdef MIKIKO_HOST_FREESTANDING
#define TEST_MAIN extern "C" int mainCRTStartup()
#else
#define TEST_MAIN int main()
#endif

using Direction = JoystickDirection;

TEST_MAIN {
  DebouncedJoystick stick(450, 200, 60);
  stick.reset(0);
  if (stick.update(1650, 1650, 0) != Direction::None ||
      stick.update(1650, 1650, 59) != Direction::None ||
      stick.update(1650, 1650, 60) != Direction::None) return 1;
  // A brief tilt or threshold noise cannot move the selection.
  if (stick.update(2350, 1650, 61) != Direction::None ||
      stick.update(1650, 1650, 90) != Direction::None ||
      stick.update(2350, 1650, 100) != Direction::None ||
      stick.update(2350, 1650, 159) != Direction::None ||
      stick.update(2350, 1650, 160) != Direction::Right) return 2;
  // Holding or changing direction without centering emits no further events.
  if (stick.update(2350, 1650, 10000) != Direction::None ||
      stick.update(500, 1650, 10100) != Direction::None) return 3;
  stick.update(1650, 1650, 10200);
  stick.update(1900, 1650, 10230);  // Outside the tighter release dead zone.
  stick.update(1650, 1650, 10240);
  if (stick.update(1650, 1650, 10299) != Direction::None ||
      stick.update(1650, 1650, 10300) != Direction::None ||
      stick.update(1650, 800, 10301) != Direction::None ||
      stick.update(1650, 800, 10361) != Direction::Up) return 4;

  // A held stick at boot or after a blocking sensor read must return to center.
  stick.reset(20000);
  if (stick.update(2500, 1650, 20000) != Direction::None ||
      stick.update(2500, 1650, 21000) != Direction::None) return 5;
  stick.update(1650, 1650, 21001);
  stick.update(1650, 1650, 21061);
  stick.update(2500, 1650, 21062);
  if (stick.update(2500, 1650, 21122) != Direction::Right) return 6;
  stick.reset(21123);
  if (stick.update(2500, 1650, 21200) != Direction::None) return 7;

  // A diagonal emits exactly one event, using its dominant axis.
  stick.reset(22000);
  stick.update(1650, 1650, 22000);
  stick.update(1650, 1650, 22060);
  stick.update(2250, 2400, 22061);
  if (stick.update(2250, 2400, 22121) != Direction::Down ||
      stick.update(2400, 2250, 22181) != Direction::None) return 8;

  stick.calibrate(0, 3300);
  if (stick.centerX() != 1650 || stick.centerY() != 1650) return 9;
  stick.calibrate(1700, 1600);
  stick.reset(23000);
  stick.update(1700, 1600, 23000);
  stick.update(1700, 1600, 23060);
  stick.update(1000, 1600, 23061);
  if (stick.update(1000, 1600, 23121) != Direction::Left) return 10;

  DebouncedJoystick inverted(450, 200, 60, true, true);
  inverted.reset(0);
  inverted.update(1650, 1650, 0);
  inverted.update(1650, 1650, 60);
  inverted.update(2400, 1650, 61);
  if (inverted.update(2400, 1650, 121) != Direction::Left) return 11;
  inverted.update(1650, 1650, 122);
  inverted.update(1650, 1650, 182);
  inverted.update(1650, 800, 183);
  if (inverted.update(1650, 800, 243) != Direction::Down) return 12;

  DebouncedJoystick wrap(450, 200, 60);
  wrap.reset(0xFFFFFFE0UL);
  wrap.update(1650, 1650, 0xFFFFFFE0UL);
  wrap.update(1650, 1650, 0x1C);
  wrap.update(2400, 1650, 0x20);
  if (wrap.update(2400, 1650, 0x5B) != Direction::None ||
      wrap.update(2400, 1650, 0x5C) != Direction::Right) return 13;

  return 0;
}
