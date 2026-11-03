#pragma once

// Optional demplot catalog: IDs must match the destination app/database.
// An empty MIKIKO_PLOT_CATALOG disables measurements until configured.
// #define MIKIKO_PLOT_CATALOG \
//   {"farm-a", "Zona A", "Bedengan Cabai"}, \
//   {"farm-a", "Zona B", "Bedengan Tomat"}
// #define MIKIKO_PLOT_CATALOG_LABEL "Kebun percobaan / farm-a"

// Copy to config_local.h, then match EVERY setting to the actual sensor manual.
// This file is an example profile, not confirmation of a particular probe.
#define MIKIKO_SENSOR_BAUD 9600
#define MIKIKO_SENSOR_SLAVE_ID 1
#define MIKIKO_SENSOR_SERIAL_FORMAT SERIAL_8N1
#define MIKIKO_SENSOR_FUNCTION 0x03
#define MIKIKO_REGISTER_N 0x0004
#define MIKIKO_REGISTER_P 0x0005
#define MIKIKO_REGISTER_K 0x0006
#define MIKIKO_REGISTER_MOISTURE 0x0000
#define MIKIKO_REGISTER_TEMPERATURE 0x0001
#define MIKIKO_REGISTER_EC 0x0002
#define MIKIKO_REGISTER_PH 0x0003
#define MIKIKO_READ_AS_BLOCK 1
#define MIKIKO_READ_FULL_SENSOR 1
#define MIKIKO_MG_KG_PER_COUNT 1.0f
#define MIKIKO_MOISTURE_PER_COUNT 0.1f
#define MIKIKO_TEMPERATURE_PER_COUNT 0.1f
#define MIKIKO_EC_PER_COUNT 1.0f
#define MIKIKO_PH_PER_COUNT 0.1f

// Keep 0 until all registers, scales, and units are confirmed. Temperature uses
// a signed 16-bit two's-complement word; other parameters use unsigned 16-bit.
// With 0 the firmware reports raw data and an unverified status.
#define MIKIKO_PROFILE_VERIFIED 0

// 0 = manual DE + /RE joined to the direction GPIO.
// 1 = an RS485 module that switches direction automatically (no direction wire).
#define MIKIKO_RS485_AUTO_DIRECTION 0

// ILI9341 2.2-inch SPI, 320x240 landscape. Pin mapping is in platformio.ini.
#define MIKIKO_TFT_ENABLED 1
#define MIKIKO_TFT_ROTATION 1  // Use 3 if the display is upside down.
#define MIKIKO_TFT_SPI_HZ 20000000UL  // Try 10000000UL with longer wires.

// HW-504: keep the stick centered at power-on. Power from 3.3 V, not 5 V.
// Correct the orientation if left/right or up/down is reversed on your mount.
#define MIKIKO_JOYSTICK_SWAP_AXES 0
#define MIKIKO_JOYSTICK_INVERT_X 0
#define MIKIKO_JOYSTICK_INVERT_Y 0
