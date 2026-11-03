#pragma once

#include <Arduino.h>

// Optional local overrides; start from config_local.example.h.
#if !defined(MIKIKO_IGNORE_LOCAL_CONFIG) && __has_include("config_local.h")
#include "config_local.h"
#endif

#ifndef MIKIKO_SENSOR_BAUD
#define MIKIKO_SENSOR_BAUD 9600
#endif
#ifndef MIKIKO_SENSOR_SLAVE_ID
#define MIKIKO_SENSOR_SLAVE_ID 1
#endif
#ifndef MIKIKO_SENSOR_SERIAL_FORMAT
#define MIKIKO_SENSOR_SERIAL_FORMAT SERIAL_8N1
#endif
#ifndef MIKIKO_SENSOR_FUNCTION
#define MIKIKO_SENSOR_FUNCTION 0x03
#endif

// EXAMPLE ONLY: a 7-in-1 layout with consecutive registers 0x0000..0x0006.
// The ESP32-C3 and seven measured parameters are confirmed; the probe's exact
// model, map, baud, and scaling still need confirmation from its own manual.
#ifndef MIKIKO_REGISTER_N
#define MIKIKO_REGISTER_N 0x0004
#endif
#ifndef MIKIKO_REGISTER_P
#define MIKIKO_REGISTER_P 0x0005
#endif
#ifndef MIKIKO_REGISTER_K
#define MIKIKO_REGISTER_K 0x0006
#endif
#ifndef MIKIKO_REGISTER_MOISTURE
#define MIKIKO_REGISTER_MOISTURE 0x0000
#endif
#ifndef MIKIKO_REGISTER_TEMPERATURE
#define MIKIKO_REGISTER_TEMPERATURE 0x0001
#endif
#ifndef MIKIKO_REGISTER_EC
#define MIKIKO_REGISTER_EC 0x0002
#endif
#ifndef MIKIKO_REGISTER_PH
#define MIKIKO_REGISTER_PH 0x0003
#endif
#ifndef MIKIKO_READ_AS_BLOCK
#define MIKIKO_READ_AS_BLOCK 1
#endif
#ifndef MIKIKO_READ_FULL_SENSOR
#define MIKIKO_READ_FULL_SENSOR 1
#endif
#ifndef MIKIKO_PROFILE_VERIFIED
#define MIKIKO_PROFILE_VERIFIED 0
#endif
#ifndef MIKIKO_MG_KG_PER_COUNT
#define MIKIKO_MG_KG_PER_COUNT 1.0f
#endif
#ifndef MIKIKO_MOISTURE_PER_COUNT
#define MIKIKO_MOISTURE_PER_COUNT 0.1f
#endif
#ifndef MIKIKO_TEMPERATURE_PER_COUNT
#define MIKIKO_TEMPERATURE_PER_COUNT 0.1f
#endif
#ifndef MIKIKO_EC_PER_COUNT
#define MIKIKO_EC_PER_COUNT 1.0f
#endif
#ifndef MIKIKO_PH_PER_COUNT
#define MIKIKO_PH_PER_COUNT 0.1f
#endif

// With an automatic-direction transceiver, set this to 1: no DE/RE GPIO used.
#ifndef MIKIKO_RS485_AUTO_DIRECTION
#define MIKIKO_RS485_AUTO_DIRECTION 0
#endif

// HW-504: power from 3.3 V, SW to the existing active-LOW button GPIO.
#ifndef MIKIKO_JOYSTICK_X_PIN
#define MIKIKO_JOYSTICK_X_PIN 0
#endif
#ifndef MIKIKO_JOYSTICK_Y_PIN
#define MIKIKO_JOYSTICK_Y_PIN 1
#endif
#ifndef MIKIKO_JOYSTICK_SWAP_AXES
#define MIKIKO_JOYSTICK_SWAP_AXES 0
#endif
#ifndef MIKIKO_JOYSTICK_INVERT_X
#define MIKIKO_JOYSTICK_INVERT_X 0
#endif
#ifndef MIKIKO_JOYSTICK_INVERT_Y
#define MIKIKO_JOYSTICK_INVERT_Y 0
#endif

// Write-only ILI9341: MISO, SD, and touch are not connected.
#ifndef MIKIKO_TFT_ENABLED
#define MIKIKO_TFT_ENABLED 1
#endif
#ifndef MIKIKO_TFT_ROTATION
#define MIKIKO_TFT_ROTATION 1
#endif
#ifndef MIKIKO_TFT_SPI_HZ
#define MIKIKO_TFT_SPI_HZ 20000000UL
#endif
// C3 defaults also support host-side configuration checks without Arduino SPI.
#ifndef MIKIKO_TFT_SCK_PIN
#define MIKIKO_TFT_SCK_PIN 20
#endif
#ifndef MIKIKO_TFT_MOSI_PIN
#define MIKIKO_TFT_MOSI_PIN 21
#endif
#ifndef MIKIKO_TFT_CS_PIN
#define MIKIKO_TFT_CS_PIN 10
#endif
#ifndef MIKIKO_TFT_DC_PIN
#define MIKIKO_TFT_DC_PIN 3
#endif
#ifndef MIKIKO_TFT_RST_PIN
#define MIKIKO_TFT_RST_PIN -1
#endif

// A08007 is opt-in: the battery profile frees ADC1 GPIO3 by moving TFT CS/DC.
#ifndef MIKIKO_BATTERY_ENABLED
#define MIKIKO_BATTERY_ENABLED 0
#endif
#ifndef MIKIKO_BATTERY_PIN
#define MIKIKO_BATTERY_PIN -1
#endif
#ifndef MIKIKO_BATTERY_UPPER_OHMS
#define MIKIKO_BATTERY_UPPER_OHMS 30100UL
#endif
#ifndef MIKIKO_BATTERY_LOWER_OHMS
#define MIKIKO_BATTERY_LOWER_OHMS 7500UL
#endif
#ifndef MIKIKO_BATTERY_CALIBRATION_PPM
#define MIKIKO_BATTERY_CALIBRATION_PPM 1000000UL
#endif
#ifndef MIKIKO_BATTERY_LOW_MV
#define MIKIKO_BATTERY_LOW_MV 3500UL
#endif
#ifndef MIKIKO_BATTERY_CRITICAL_MV
#define MIKIKO_BATTERY_CRITICAL_MV 3300UL
#endif

namespace config {
constexpr char kFirmwareVersion[] = "0.10.0";
constexpr char kDeviceId[] = "soil-tester-01";
constexpr int kRxPin = MIKIKO_RS485_RX_PIN;
constexpr int kTxPin = MIKIKO_RS485_TX_PIN;
constexpr int kDirectionPin = MIKIKO_RS485_AUTO_DIRECTION ? -1 : MIKIKO_RS485_DIR_PIN;
constexpr int kButtonPin = MIKIKO_BUTTON_PIN;
constexpr int kJoystickXPin = MIKIKO_JOYSTICK_X_PIN;
constexpr int kJoystickYPin = MIKIKO_JOYSTICK_Y_PIN;
constexpr bool kJoystickSwapAxes = MIKIKO_JOYSTICK_SWAP_AXES;
constexpr bool kJoystickInvertX = MIKIKO_JOYSTICK_INVERT_X;
constexpr bool kJoystickInvertY = MIKIKO_JOYSTICK_INVERT_Y;
constexpr uint32_t kJoystickPollMs = 20;
constexpr uint32_t kJoystickDebounceMs = 60;
constexpr int kJoystickEnterMv = 450;
constexpr int kJoystickReleaseMv = 200;
constexpr bool kTftEnabled = MIKIKO_TFT_ENABLED;
constexpr int kTftSckPin = MIKIKO_TFT_SCK_PIN;
constexpr int kTftMosiPin = MIKIKO_TFT_MOSI_PIN;
constexpr int kTftCsPin = MIKIKO_TFT_CS_PIN;
constexpr int kTftDcPin = MIKIKO_TFT_DC_PIN;
constexpr int kTftRstPin = MIKIKO_TFT_RST_PIN;
constexpr uint8_t kTftRotation = MIKIKO_TFT_ROTATION;
constexpr uint32_t kTftSpiHz = MIKIKO_TFT_SPI_HZ;
constexpr bool kBatteryEnabled = MIKIKO_BATTERY_ENABLED;
constexpr int kBatteryPin = kBatteryEnabled ? MIKIKO_BATTERY_PIN : -1;
constexpr uint32_t kBatteryUpperOhms = MIKIKO_BATTERY_UPPER_OHMS;
constexpr uint32_t kBatteryLowerOhms = MIKIKO_BATTERY_LOWER_OHMS;
constexpr uint32_t kBatteryCalibrationPpm = MIKIKO_BATTERY_CALIBRATION_PPM;
constexpr uint32_t kBatteryLowMv = MIKIKO_BATTERY_LOW_MV;
constexpr uint32_t kBatteryCriticalMv = MIKIKO_BATTERY_CRITICAL_MV;
constexpr uint32_t kBatteryPollMs = 2000;
constexpr uint32_t kConsoleBaud = 115200;
constexpr uint32_t kSensorBaud = MIKIKO_SENSOR_BAUD;
constexpr uint8_t kSlaveId = MIKIKO_SENSOR_SLAVE_ID;
constexpr uint32_t kSerialFormat = MIKIKO_SENSOR_SERIAL_FORMAT;
constexpr uint8_t kFunction = MIKIKO_SENSOR_FUNCTION;
constexpr uint16_t kRegisters[] = {MIKIKO_REGISTER_N, MIKIKO_REGISTER_P,
                                  MIKIKO_REGISTER_K, MIKIKO_REGISTER_MOISTURE,
                                  MIKIKO_REGISTER_TEMPERATURE, MIKIKO_REGISTER_EC,
                                  MIKIKO_REGISTER_PH};
constexpr bool kReadAsBlock = MIKIKO_READ_AS_BLOCK;
constexpr bool kReadFullSensor = MIKIKO_READ_FULL_SENSOR;
constexpr bool kFullBlock = kReadAsBlock &&
    MIKIKO_REGISTER_TEMPERATURE == MIKIKO_REGISTER_MOISTURE + 1 &&
    MIKIKO_REGISTER_EC == MIKIKO_REGISTER_MOISTURE + 2 &&
    MIKIKO_REGISTER_PH == MIKIKO_REGISTER_MOISTURE + 3 &&
    MIKIKO_REGISTER_N == MIKIKO_REGISTER_MOISTURE + 4 &&
    MIKIKO_REGISTER_P == MIKIKO_REGISTER_MOISTURE + 5 &&
    MIKIKO_REGISTER_K == MIKIKO_REGISTER_MOISTURE + 6;
constexpr bool kProfileVerified = MIKIKO_PROFILE_VERIFIED;
constexpr float kMgKgPerCount = MIKIKO_MG_KG_PER_COUNT;
constexpr float kMoisturePerCount = MIKIKO_MOISTURE_PER_COUNT;
constexpr float kTemperaturePerCount = MIKIKO_TEMPERATURE_PER_COUNT;
constexpr float kEcPerCount = MIKIKO_EC_PER_COUNT;
constexpr float kPhPerCount = MIKIKO_PH_PER_COUNT;
constexpr uint32_t kDebounceMs = 40;
// Initial delay only. Increase to match the actual sensor's warm-up requirement.
constexpr uint32_t kSensorWarmupMs = 2000;
constexpr uint8_t kMaxAttempts = 2;
constexpr uint32_t kRetryDelayMs = 150;
// At least 3.5 characters (11 bits each), rounded up; >= 2 ms at high baud.
constexpr uint32_t kFrameGapMs = (38500UL / kSensorBaud) + 2;

// C++11 recursion keeps duplicate-pin mistakes a compile-time error.
constexpr bool pinDiffersFromRest(const int* pins, unsigned count, unsigned i,
                                  unsigned j) {
  return j >= count || ((pins[i] < 0 || pins[j] < 0 || pins[i] != pins[j]) &&
                         pinDiffersFromRest(pins, count, i, j + 1));
}
constexpr bool pinsAreDistinct(const int* pins, unsigned count, unsigned i = 0) {
  return i >= count || (pinDiffersFromRest(pins, count, i, i + 1) &&
                         pinsAreDistinct(pins, count, i + 1));
}
constexpr int kInputPins[] = {kRxPin, kTxPin, kDirectionPin, kButtonPin,
                              kJoystickXPin, kJoystickYPin, kBatteryPin};
constexpr int kAssignedPins[] = {kRxPin, kTxPin, kDirectionPin, kButtonPin,
                                 kTftSckPin, kTftMosiPin, kTftCsPin,
                                 kTftDcPin, kTftRstPin,
                                 kJoystickXPin, kJoystickYPin, kBatteryPin};
static_assert(pinsAreDistinct(kInputPins, 7),
              "Joystick, UART, direction, and SW must use separate GPIO pins.");
static_assert(!kTftEnabled || pinsAreDistinct(kAssignedPins, 12),
              "TFT, joystick, UART, direction, and SW must use separate GPIO pins.");
static_assert(!kTftEnabled || (kTftSckPin >= 0 && kTftMosiPin >= 0 &&
                  kTftCsPin >= 0 && kTftDcPin >= 0 && kTftRstPin >= -1),
              "Wire TFT SPI/control pins. RESET=-1 uses software reset; tie TFT RESET to 3.3V.");
#if defined(CONFIG_IDF_TARGET_ESP32C3)
static_assert(!kBatteryEnabled || (kBatteryPin >= 0 && kBatteryPin <= 4 && kBatteryPin != 2),
              "Battery requires an ADC1 pin GPIO0..4 excluding strapping GPIO2.");
static_assert(kJoystickXPin >= 0 && kJoystickXPin <= 4 &&
                  kJoystickYPin >= 0 && kJoystickYPin <= 4,
              "ESP32-C3 joystick axes require ADC1 pins GPIO0..4.");
#elif defined(CONFIG_IDF_TARGET_ESP32)
static_assert(!kBatteryEnabled || (kBatteryPin >= 32 && kBatteryPin <= 39),
              "Battery requires an ADC1 pin GPIO32..39.");
static_assert(kJoystickXPin >= 32 && kJoystickXPin <= 39 &&
                  kJoystickYPin >= 32 && kJoystickYPin <= 39,
              "Classic ESP32 joystick axes require ADC1 pins GPIO32..39.");
#endif
static_assert(kBatteryUpperOhms > 0 && kBatteryUpperOhms <= 1000000 &&
                  kBatteryLowerOhms > 0 && kBatteryLowerOhms <= 1000000,
              "Battery divider resistors must be 1..1000000 ohms.");
static_assert(kBatteryCalibrationPpm >= 500000 && kBatteryCalibrationPpm <= 1500000,
              "Battery calibration must be 0.5..1.5 times nominal.");
static_assert(kBatteryCriticalMv >= 2500 && kBatteryCriticalMv < kBatteryLowMv &&
                  kBatteryLowMv <= 4200,
              "Battery thresholds require 2500 <= critical < low <= 4200 mV.");
static_assert(MIKIKO_TFT_ROTATION == 1 || MIKIKO_TFT_ROTATION == 3,
              "The seven-parameter screen requires landscape rotation 1 or 3.");
static_assert(kTftSpiHz >= 1000000UL && kTftSpiHz <= 40000000UL,
              "Use a TFT SPI clock from 1 to 40 MHz; default is 20 MHz.");

static_assert(MIKIKO_SENSOR_SLAVE_ID >= 1 && MIKIKO_SENSOR_SLAVE_ID <= 247,
              "Use a unicast Modbus slave ID from 1 to 247.");
static_assert(kSensorBaud >= 2400 && kSensorBaud <= 115200,
              "Confirm the sensor baud rate (supported configuration: 2400..115200).");
static_assert(kFunction == 0x03 || kFunction == 0x04,
              "This firmware supports read holding/input registers only.");
static_assert(MIKIKO_REGISTER_N >= 0 && MIKIKO_REGISTER_N <= 0xFFFF &&
                  MIKIKO_REGISTER_P >= 0 && MIKIKO_REGISTER_P <= 0xFFFF &&
                  MIKIKO_REGISTER_K >= 0 && MIKIKO_REGISTER_K <= 0xFFFF &&
                  MIKIKO_REGISTER_MOISTURE >= 0 && MIKIKO_REGISTER_MOISTURE <= 0xFFFF &&
                  MIKIKO_REGISTER_TEMPERATURE >= 0 && MIKIKO_REGISTER_TEMPERATURE <= 0xFFFF &&
                  MIKIKO_REGISTER_EC >= 0 && MIKIKO_REGISTER_EC <= 0xFFFF &&
                  MIKIKO_REGISTER_PH >= 0 && MIKIKO_REGISTER_PH <= 0xFFFF,
              "Use 16-bit zero-based register addresses from the sensor manual.");
static_assert(!kReadAsBlock ||
                  (MIKIKO_REGISTER_P == MIKIKO_REGISTER_N + 1 &&
                   MIKIKO_REGISTER_K == MIKIKO_REGISTER_N + 2),
              "Block reading requires consecutive N/P/K registers; otherwise set MIKIKO_READ_AS_BLOCK=0.");
static_assert(kMgKgPerCount > 0.0f && kMoisturePerCount > 0.0f &&
                  kTemperaturePerCount > 0.0f && kEcPerCount > 0.0f && kPhPerCount > 0.0f,
              "The sensor conversion scales must be positive.");
static_assert(kRxPin != kTxPin && kButtonPin != kRxPin &&
                  kButtonPin != kTxPin && kDirectionPin != kButtonPin &&
                  kDirectionPin != kRxPin && kDirectionPin != kTxPin,
              "UART, direction, and button pins must be distinct.");
}  // namespace config
