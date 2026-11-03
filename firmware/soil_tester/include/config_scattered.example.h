#pragma once

// Alternative EXAMPLE for JXBS-style scattered 7-in-1 registers.
// Copy to config_local.h ONLY if the actual probe manual matches this layout.
// The word "7-in-1" does not identify a register map or baud rate.
#define MIKIKO_SENSOR_BAUD 9600
#define MIKIKO_SENSOR_SLAVE_ID 1
#define MIKIKO_SENSOR_SERIAL_FORMAT SERIAL_8N1
#define MIKIKO_SENSOR_FUNCTION 0x03
#define MIKIKO_REGISTER_N 0x001E
#define MIKIKO_REGISTER_P 0x001F
#define MIKIKO_REGISTER_K 0x0020
#define MIKIKO_REGISTER_MOISTURE 0x0012
#define MIKIKO_REGISTER_TEMPERATURE 0x0013
#define MIKIKO_REGISTER_EC 0x0015
#define MIKIKO_REGISTER_PH 0x0006
#define MIKIKO_READ_AS_BLOCK 1
#define MIKIKO_READ_FULL_SENSOR 1
#define MIKIKO_MG_KG_PER_COUNT 1.0f
#define MIKIKO_MOISTURE_PER_COUNT 0.1f
#define MIKIKO_TEMPERATURE_PER_COUNT 0.1f
#define MIKIKO_EC_PER_COUNT 1.0f
#define MIKIKO_PH_PER_COUNT 0.01f
#define MIKIKO_PROFILE_VERIFIED 0
#define MIKIKO_RS485_AUTO_DIRECTION 0
