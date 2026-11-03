#pragma once

#include <stdint.h>

// Host tests include config.h but do not initialize or emulate UART hardware.
#define SERIAL_8N1 0x800001c
