#pragma once
#include "measurement_record.h"

// Fixed-size messages cross the network task boundary. UI and NVS outbox stay
// on the Arduino loop; HTTPS/authentication never block joystick polling.
constexpr uint8_t kCloudFarmCapacity = 24;
struct CloudFarm {
  char id[32] = {}, name[64] = {}, location[64] = {};
};
struct CloudState {
  uint32_t revision = 0;
  bool configured = false, wifi = false, paired = false, catalogReady = false;
  char ownerUid[129] = {}, pairingCode[13] = {};
  char status[64] = "Atur Wi-Fi melalui USB";
  uint8_t farmCount = 0;
  CloudFarm farms[kCloudFarmCapacity];
};
struct CloudUpload {
  MeasurementRecord record;
  char ownerUid[129] = {};
};
struct CloudReceipt { char id[72] = {}; bool confirmed = false; };
namespace cloud {
void begin();
void snapshot(CloudState& state);
bool configure(const char* ssid, const char* password);
void refresh();
bool submit(const CloudUpload& message);
bool receipt(CloudReceipt& result);
}
