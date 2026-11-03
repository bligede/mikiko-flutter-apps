#pragma once

#include <stdint.h>

// Modbus temperature is a signed two's-complement word. Decode explicitly so
// the conversion is independent of implementation-defined uint16 -> int16 casts.
inline float soilTemperatureC(uint16_t raw, float scale) {
  const int32_t signedValue = raw > 0x7FFF ? static_cast<int32_t>(raw) - 65536 : raw;
  return signedValue * scale;
}
