#pragma once
#include <stdint.h>
#include <stddef.h>
#include "plot_catalog.h"
#include "battery_status.h"

inline bool copyField(char* dest, size_t capacity, const char* src) {
  if (!src || !*src) return false;
  size_t n = 0;
  while (src[n]) { if (n + 1 >= capacity) return false; ++n; }
  for (size_t i = 0; i <= n; ++i) dest[i] = src[i];
  return true;
}
inline bool sameField(const char* a, const char* b) {
  if (!a || !b) return false;
  while (*a && *a == *b) { ++a; ++b; }
  return *a == *b;
}
struct MeasurementRecord {
  char id[72] = {};
  char deviceId[32] = {}, firmware[16] = {};
  char farmId[32] = {}, plotId[40] = {}, plotName[40] = {};
  uint32_t sequence = 0, startedAt = 0, measuredAt = 0;
  uint32_t batterySampleAt = 0;
  BatteryReading battery;
  uint16_t values[7] = {};
  float scaled[7] = {};
  bool full = true, profileVerified = false;
  uint8_t attempts = 0;
  bool identify(const PlotDefinition& plot, const char* measurementId) {
    return copyField(id, sizeof(id), measurementId) &&
           copyField(farmId, sizeof(farmId), plot.farmId) &&
           copyField(plotId, sizeof(plotId), plot.id) &&
           copyField(plotName, sizeof(plotName), plot.name);
  }
};
constexpr uint8_t kOutboxCapacity = 8;
struct Outbox {
  uint32_t schema = 1;
  uint32_t count = 0;
  MeasurementRecord records[kOutboxCapacity];
  bool push(const MeasurementRecord& record) {
    if (count >= kOutboxCapacity || !record.id[0] || !record.plotId[0]) return false;
    for (uint32_t i = 0; i < count; ++i)
      if (sameField(records[i].id, record.id)) return false;
    records[count++] = record; return true;
  }
  bool acknowledge(const char* id) {
    for (uint32_t i = 0; i < count; ++i) {
      if (!sameField(records[i].id, id)) continue;
      for (uint32_t j = i + 1; j < count; ++j) records[j - 1] = records[j];
      records[--count] = MeasurementRecord{};
      return true;
    }
    return false;
  }
};
inline uint32_t recordCrc(const void* data, size_t bytes) {
  const uint8_t* p = static_cast<const uint8_t*>(data);
  uint32_t crc = 0xffffffffUL;
  for (size_t i = 0; i < bytes; ++i) {
    crc ^= p[i];
    for (uint8_t bit = 0; bit < 8; ++bit)
      crc = (crc >> 1) ^ (0xedb88320UL & (0UL - (crc & 1)));
  }
  return ~crc;
}
struct StoredOutbox {
  uint32_t magic = 0x4d4b4f31, bytes = sizeof(Outbox), crc = 0;
  Outbox data;
  void seal() { crc = recordCrc(&data, sizeof(data)); }
  bool valid() const {
    return magic == 0x4d4b4f31 && bytes == sizeof(Outbox) && data.schema == 1 &&
           data.count <= kOutboxCapacity && crc == recordCrc(&data, sizeof(data));
  }
};
