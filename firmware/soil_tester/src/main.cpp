#include <Arduino.h>
#include <ArduinoJson.h>
#include <ModbusMaster.h>
#include <Preferences.h>
#include <esp_system.h>
#include <string.h>

#include "config.h"
#include "battery_status.h"
#include "debounced_button.h"
#include "debounced_joystick.h"
#include "display.h"
#include "soil_values.h"
#include "ui_navigation.h"
#include "idle_face.h"
#include "modbus_probe.h"
#include "cloud_link.h"
#include "cloud_identity.h"
#include "cloud_config.h"

namespace {
HardwareSerial sensorPort(1);
ModbusMaster sensor;
Preferences preferences;
DebouncedButton button(config::kDebounceMs);
DebouncedJoystick joystick(config::kJoystickEnterMv,config::kJoystickReleaseMv,
                          config::kJoystickDebounceMs,config::kJoystickInvertX,config::kJoystickInvertY);
UiNavigation navigation(config::kReadFullSensor,26,3);
enum class CloudPage { Connection, Gardens, Working };
CloudPage cloudPage=CloudPage::Connection;
CloudState cloudState;
CloudFarm selectedFarm;
char selectedOwner[129]={};
char cloudPlotIds[26][16]={},cloudPlotNames[26][40]={};
PlotDefinition cloudPlots[26];
uint8_t farmIndex=0;
bool autoOpenGardens=true,cloudInFlight=false,lastCloudAcknowledged=false;
uint32_t cloudAttemptAt=0;
CloudIdentityStore cloudIdentities,identityCandidate,identityVerify;
bool identityStorageOk=true;
IdleFace idleFace;
uint32_t robotRenderedAt=0,robotFrameCount=0;
uint32_t bootAt=0, sequence=0, joystickPolledAt=0, renderCount=0, batteryPolledAt=0;
uint32_t bootNonce[2] = {};
BatteryReading batteryReading;
Outbox outbox;
// NVS buffers live outside the 8 KB Arduino loop stack.
StoredOutbox storageBuffer, verifyBuffer;
MeasurementRecord lastResult;
bool storageOk=false, hasResult=false, lastSuccess=false, lastAcknowledged=false, waitingAck=false;
bool lastDurable=false;
bool syncTimedOut=false;
uint32_t exportStartedAt=0;
constexpr uint32_t kAckTimeoutMs=10000;
uint8_t lastError=0;
char ackLine[256] = {};
size_t ackLength=0;
bool collectingAck=false, ackOverflow=false;
uint32_t ackStartedAt=0;
void handleUiAction(UiAction action);
void showCurrentPage();
bool commitOutbox(const Outbox& candidate);

bool stampCloudIdentity(const MeasurementRecord& record) {
  if(!storageOk || !identityStorageOk || !selectedOwner[0])return false;
  identityCandidate=cloudIdentities;
  if(!identityCandidate.stamp(record.id,selectedOwner,outbox))return false;
  identityCandidate.seal();
  if(preferences.putBytes("cloud-owner-v1",&identityCandidate,sizeof(identityCandidate))!=sizeof(identityCandidate) ||
     preferences.getBytes("cloud-owner-v1",&identityVerify,sizeof(identityVerify))!=sizeof(identityVerify) ||
     !identityVerify.valid() || identityVerify.crc!=identityCandidate.crc){identityStorageOk=false;return false;}
  cloudIdentities=identityCandidate;return true;
}
uint8_t legacyPending() {
  uint8_t count=0;
  for(uint8_t i=0;i<outbox.count;++i) {
    const char* owner=cloudIdentities.owner(outbox.records[i].id);
    if(!owner || !sameField(owner,cloudState.ownerUid))++count;
  }
  return count;
}
void selectGarden() {
  if(!cloudState.catalogReady || !cloudState.paired || farmIndex>=cloudState.farmCount)return;
  if(hasResult && lastSuccess && !lastDurable){display::notice("Hasil belum tersimpan","Salin hasil RAM lewat USB sebelum ganti kebun.");return;}
  selectedFarm=cloudState.farms[farmIndex];strlcpy(selectedOwner,cloudState.ownerUid,sizeof(selectedOwner));
  for(uint8_t i=0;i<26;++i) {
    snprintf(cloudPlotIds[i],sizeof(cloudPlotIds[i]),"demplot-%02u",i+1);
    snprintf(cloudPlotNames[i],sizeof(cloudPlotNames[i]),"Demplot %u",i+1);
    cloudPlots[i]={selectedFarm.id,cloudPlotIds[i],cloudPlotNames[i]};
  }
  navigation=UiNavigation(config::kReadFullSensor,26,preferences.getUChar("plot-count",3));
  hasResult=false;lastSuccess=false;lastAcknowledged=false;lastCloudAcknowledged=false;
  cloudPage=CloudPage::Working;display::invalidate();showCurrentPage();
  Serial.printf("CLOUD_GARDEN_SELECTED farm_id=%s\n",selectedFarm.id);
}
void pollCloud() {
  const uint32_t previous=cloudState.revision;
  cloud::snapshot(cloudState);
  if(previous!=cloudState.revision) {
    Serial.printf("CLOUD_STATUS wifi=%u paired=%u catalog=%u farms=%u status=%s\n",cloudState.wifi,cloudState.paired,cloudState.catalogReady,cloudState.farmCount,cloudState.status);
    if(selectedOwner[0] && (!cloudState.paired || !sameField(selectedOwner,cloudState.ownerUid))) {
      selectedOwner[0]=0;selectedFarm=CloudFarm{};cloudPage=CloudPage::Connection;autoOpenGardens=true;
      navigation.editCount();
    }
    if(selectedOwner[0] && cloudState.catalogReady) {
      bool exists=false;
      for(uint8_t i=0;i<cloudState.farmCount;++i)if(sameField(selectedFarm.id,cloudState.farms[i].id))exists=true;
      if(!exists){selectedOwner[0]=0;selectedFarm=CloudFarm{};cloudPage=CloudPage::Gardens;navigation.editCount();}
    }
    if(cloudPage==CloudPage::Connection && autoOpenGardens && cloudState.paired && cloudState.catalogReady)cloudPage=CloudPage::Gardens;
    if(farmIndex>=cloudState.farmCount)farmIndex=0;
    if(cloudPage!=CloudPage::Working || navigation.page()==UiPage::Sync){display::invalidate();showCurrentPage();}
  }
  CloudReceipt receipt;
  if(cloud::receipt(receipt)) {
    cloudInFlight=false;cloudAttemptAt=millis();
    if(receipt.confirmed) {
      Outbox candidate=outbox;
      if(candidate.acknowledge(receipt.id) && commitOutbox(candidate)) {
        if(hasResult && sameField(lastResult.id,receipt.id)){lastAcknowledged=true;lastCloudAcknowledged=true;}
        Serial.printf("CLOUD_STORED measurement_id=%s pending=%lu\n",receipt.id,static_cast<unsigned long>(outbox.count));
        if(cloudPage==CloudPage::Working && (navigation.page()==UiPage::Sync || navigation.page()==UiPage::Result)) {display::invalidate();showCurrentPage();}
      }
    }
  }
  if(!cloudInFlight && storageOk && cloudState.wifi && cloudState.paired &&
     static_cast<uint32_t>(millis()-cloudAttemptAt)>=10000) {
    for(uint8_t i=0;i<outbox.count;++i) {
      const char* owner=cloudIdentities.owner(outbox.records[i].id);
      if(!owner || !sameField(owner,cloudState.ownerUid))continue;
      CloudUpload message;message.record=outbox.records[i];strlcpy(message.ownerUid,owner,sizeof(message.ownerUid));
      if(cloud::submit(message)){cloudInFlight=true;cloudAttemptAt=millis();}break;
    }
  }
}

bool buttonPressed() { return digitalRead(config::kButtonPin)==LOW; }
const char* pageName(UiPage page) {
  switch(page) {
    case UiPage::PlotCount: return "jumlah_demplot";
    case UiPage::Plots: return "demplot";
    case UiPage::Ready: return "siap";
    case UiPage::Result: return "hasil";
    case UiPage::ResultMenu: return "menu_hasil";
    case UiPage::DeviceMenu: return "menu_alat";
    case UiPage::Error: return "gagal";
    case UiPage::Sync: return "antrean";
    case UiPage::Info: return "info";
    case UiPage::Battery: return "baterai";
  }
  return "unknown";
}
bool commitOutbox(const Outbox& candidate) {
  storageBuffer.data=candidate; storageBuffer.seal();
  if (!storageOk || preferences.putBytes("outbox-v1",&storageBuffer,sizeof(storageBuffer))!=sizeof(storageBuffer)) {
    storageOk=false; return false;
  }
  if (preferences.getBytes("outbox-v1",&verifyBuffer,sizeof(verifyBuffer))!=sizeof(verifyBuffer) ||
      !verifyBuffer.valid() || verifyBuffer.crc!=storageBuffer.crc) {
    storageOk=false; return false;
  }
  outbox=candidate; return true;
}
void loadOutbox() {
  storageOk=preferences.begin("mikiko-soil",false);
  if (!storageOk) return;
  navigation.restoreCount(preferences.getUChar("plot-count",plots::kDefaultCount));
  if (!preferences.isKey("outbox-v1")) return;
  if (preferences.getBytesLength("outbox-v1")!=sizeof(storageBuffer) ||
      preferences.getBytes("outbox-v1",&storageBuffer,sizeof(storageBuffer))!=sizeof(storageBuffer) || !storageBuffer.valid()) {
    // Never silently erase an incompatible/corrupt queue.
    storageOk=false; return;
  }
  outbox=storageBuffer.data;
  if (outbox.count) {
    lastResult=outbox.records[outbox.count-1];
    hasResult=lastSuccess=lastDurable=true;
    uint8_t index=255;
    for(uint8_t i=0;i<plots::kCount;++i)
      if(sameField(lastResult.farmId,plots::kItems[i].farmId) && sameField(lastResult.plotId,plots::kItems[i].id)) index=i;
    navigation.resultAvailable(index,lastResult.full);
  }
}
void updateBattery(bool force=false) {
  if (!config::kBatteryEnabled) return;
  const uint32_t now=millis();
  if (!force && static_cast<uint32_t>(now-batteryPolledAt)<config::kBatteryPollMs) return;
  batteryPolledAt=now;
  uint32_t total=0;
  analogReadMilliVolts(config::kBatteryPin);
  for (uint8_t i=0;i<16;++i) total+=analogReadMilliVolts(config::kBatteryPin);
  batteryReading.enabled=true; batteryReading.adcMv=(total+8)/16;
  batteryReading.millivolts=batteryMillivolts(batteryReading.adcMv,config::kBatteryUpperOhms,
                                           config::kBatteryLowerOhms,config::kBatteryCalibrationPpm);
  batteryReading.state=batteryState(batteryReading.millivolts,config::kBatteryLowMv,config::kBatteryCriticalMv);
  if (batteryReading.adcMv>=1000) batteryReading.state=BatteryState::CheckVoltage;
  display::battery(batteryReading);
  Serial.printf("{\"type\":\"battery_status\",\"device_id\":\"%s\",\"uptime_ms\":%lu,"
                "\"adc_mv\":%lu,\"measured_mv\":%lu,\"voltage_mv\":",config::kDeviceId,
                static_cast<unsigned long>(now),static_cast<unsigned long>(batteryReading.adcMv),
                static_cast<unsigned long>(batteryReading.millivolts));
  if (batteryReading.valid()) Serial.print(batteryReading.millivolts); else Serial.print("null");
  Serial.printf(",\"status\":\"%s\",\"valid\":%s,\"calibration\":\"nominal_plus_config\"}\n",
                batteryStateName(batteryReading.state),batteryReading.valid()?"true":"false");
}
void sampleJoystick(int& xMv,int& yMv) {
  uint32_t x=0,y=0;
  for(uint8_t i=0;i<4;++i) {
    x+=analogReadMilliVolts(config::kJoystickXPin); y+=analogReadMilliVolts(config::kJoystickYPin);
  }
  xMv=(config::kJoystickSwapAxes?y:x)/4; yMv=(config::kJoystickSwapAxes?x:y)/4;
}
void initializeJoystick() {
  pinMode(config::kJoystickXPin,INPUT); pinMode(config::kJoystickYPin,INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(config::kJoystickXPin,ADC_11db);
  analogSetPinAttenuation(config::kJoystickYPin,ADC_11db);
  int x=0,y=0;
  for(uint8_t i=0;i<16;++i) {
    int sx,sy; sampleJoystick(sx,sy); x+=sx; y+=sy; delay(2);
  }
  joystick.calibrate(x/16,y/16); joystick.reset(millis()); joystickPolledAt=millis();
}
void showCurrentPage() {
  if(idleFace.active()) return;
  display::cloudContext(cloudPage==CloudPage::Working?selectedFarm.name:"",cloudState.status,outbox.count);
  if(cloudPage==CloudPage::Connection) {
    display::cloudConnection(cloudState.status,cloudState.pairingCode,cloudState.wifi,cloudState.paired);return;
  }
  if(cloudPage==CloudPage::Gardens) {
    const CloudFarm& farm=cloudState.farms[farmIndex<kCloudFarmCapacity?farmIndex:0];
    display::gardens(farm.name,farm.location,farmIndex,cloudState.farmCount,cloudState.status);return;
  }
  if(navigation.page()==UiPage::Ready && !navigation.confirmed())navigation.choosePlot();
  const uint32_t started=millis();
  Serial.printf("UI_RENDER_BEGIN count=%lu page=%s focus=%u plot_index=%u result_tab=%u plot_count=%u draft_count=%u setup_confirmed=%u heap=%lu\n",
                static_cast<unsigned long>(++renderCount),pageName(navigation.page()),navigation.focus(),
                navigation.plotIndex(),navigation.resultTab(),navigation.plotCount(),navigation.draftCount(),
                navigation.countConfirmed(),static_cast<unsigned long>(ESP.getFreeHeap()));
  switch(navigation.page()) {
    case UiPage::PlotCount: display::plotCount(navigation.draftCount(),navigation.capacity());break;
    case UiPage::Plots: display::plots(navigation.plotIndex(),navigation.plotCount(),cloudPlots); break;
    case UiPage::Ready:
      display::ready(cloudPlots[navigation.plotIndex()],navigation.full(),navigation.focus());
      break;
    case UiPage::Info: display::info(joystick.centerX(),joystick.centerY()); break;
    case UiPage::Battery: display::batteryDetail();break;
    case UiPage::Sync:
      display::cloudQueue(cloudState.status,outbox.count,legacyPending());break;
    case UiPage::ResultMenu:
      display::resultMenu(lastResult,navigation.focus());break;
    case UiPage::DeviceMenu: display::deviceMenu(navigation.focus());break;
    case UiPage::Error:
      display::error(lastResult,lastError,navigation.focus());break;
    case UiPage::Result:
      if (!hasResult || !lastSuccess) display::emptyResult(navigation.focus());
      else if (lastSuccess) display::reading(lastResult,navigation.resultTab(),lastAcknowledged,lastDurable,lastCloudAcknowledged);
      break;
  }
  Serial.printf("UI_RENDER_DONE page=%s duration_ms=%lu\n",pageName(navigation.page()),
                static_cast<unsigned long>(millis()-started));
}
bool uiActivity(const char* source) {
  if(!idleFace.input(millis())) return false;
  Serial.printf("IDLE_WAKE source=%s page=%s focus=%u plot_index=%u wake_only=1\n",
                source,pageName(navigation.page()),navigation.focus(),navigation.plotIndex());
  display::invalidate();showCurrentPage();
  // Do not let the same held press/tilt run an action after waking.
  button.reset(buttonPressed(),millis());joystick.reset(millis());joystickPolledAt=millis();
  return true;
}
void navigateUi(JoystickDirection d,const char* source,int x,int y) {
  if(d==JoystickDirection::None || uiActivity(source)) return;
  if(cloudPage==CloudPage::Connection) {
    if(d==JoystickDirection::Right) {
      if(cloudState.paired && cloudState.catalogReady)cloudPage=CloudPage::Gardens;
      else cloud::refresh();
    }
    showCurrentPage();return;
  }
  if(cloudPage==CloudPage::Gardens) {
    if(d==JoystickDirection::Left){cloudPage=CloudPage::Connection;autoOpenGardens=false;}
    else if(d==JoystickDirection::Right){if(cloudState.farmCount)selectGarden();else cloud::refresh();return;}
    else if(cloudState.farmCount)farmIndex=(farmIndex+cloudState.farmCount+(d==JoystickDirection::Down?1:-1))%cloudState.farmCount;
    showCurrentPage();return;
  }
  if(d==JoystickDirection::Left && navigation.page()==UiPage::PlotCount) {
    cloudPage=CloudPage::Gardens;display::invalidate();showCurrentPage();return;
  }
  const UiPage before=navigation.page();
  if(d==JoystickDirection::Right) {
    const UiAction action=navigation.choose();
    Serial.printf("UI_SELECT source=%s action=%u from=%s page=%s\n",source,static_cast<unsigned>(action),pageName(before),pageName(navigation.page()));
    handleUiAction(action);return;
  }
  if (!navigation.navigate(d)) return;
  Serial.printf("UI_NAV source=%s direction=%u x_mv=%d y_mv=%d from=%s to=%s\n",
                source,static_cast<unsigned>(d),x,y,pageName(before),pageName(navigation.page()));
  showCurrentPage();
}
void beforeTransmission() {
  delay(config::kFrameGapMs);
  if(config::kDirectionPin>=0) { digitalWrite(config::kDirectionPin,HIGH); delayMicroseconds(100); }
}
void afterTransmission() {
  // With /RE high, MAX485 RO is high impedance; the temporary divider pulls
  // RX low and the UART can queue a spurious 00 during our own transmission.
  // Drain TX then discard local RX while the external receiver is STILL off.
  // Only then enable reception, so no actual sensor response is discarded.
  if(config::kDirectionPin>=0) sensorPort.flush(false);
  else sensorPort.flush(true);
  if(config::kDirectionPin>=0) digitalWrite(config::kDirectionPin,LOW);
}
const char* errorName(uint8_t code) {
  switch(code) {
    case 0x01: return "illegal_function";
    case 0x02: return "illegal_register";
    case 0x03: return "illegal_data_value";
    case 0x04: return "sensor_failure";
    case 0xe0: return "wrong_slave_id";
    case 0xe1: return "wrong_function";
    case 0xe2: return "timeout";
    case 0xe3: return "crc_error";
    default: return "modbus_error";
  }
}
uint8_t readRegisters(uint16_t start,uint8_t count) {
  sensor.clearResponseBuffer();
  return config::kFunction==0x04 ? sensor.readInputRegisters(start,count) : sensor.readHoldingRegisters(start,count);
}
uint8_t readSensor(uint16_t (&values)[7],bool full) {
  if(full && config::kFullBlock) {
    const uint8_t code=readRegisters(config::kRegisters[3],7);
    if(code!=ModbusMaster::ku8MBSuccess) return code;
    for(uint8_t i=0;i<7;++i) values[i]=sensor.getResponseBuffer(config::kRegisters[i]-config::kRegisters[3]);
    return ModbusMaster::ku8MBSuccess;
  }
  if(config::kReadAsBlock) {
    const uint8_t code=readRegisters(config::kRegisters[0],3);
    if(code!=ModbusMaster::ku8MBSuccess) return code;
    for(uint8_t i=0;i<3;++i) values[i]=sensor.getResponseBuffer(i);
  } else {
    for(uint8_t i=0;i<3;++i) {
      const uint8_t code=readRegisters(config::kRegisters[i],1);
      if(code!=ModbusMaster::ku8MBSuccess) return code;
      values[i]=sensor.getResponseBuffer(0);
    }
  }
  if(full) for(uint8_t i=3;i<7;++i) {
    const uint8_t code=readRegisters(config::kRegisters[i],1);
    if(code!=ModbusMaster::ku8MBSuccess) return code;
    values[i]=sensor.getResponseBuffer(0);
  }
  return ModbusMaster::ku8MBSuccess;
}
// Escape all metadata; user-defined IDs can contain quotes/backslashes.
void jsonString(const char* s) {
  Serial.print('"');
  for(const uint8_t* p=reinterpret_cast<const uint8_t*>(s);*p;++p) {
    if(*p=='"' || *p=='\\') { Serial.print('\\'); Serial.write(*p); }
    else if(*p<32) Serial.printf("\\u%04x",*p);
    else Serial.write(*p);
  }
  Serial.print('"');
}
void printIdentity(const MeasurementRecord& r) {
  Serial.print("\"measurement_id\":"); jsonString(r.id);
  Serial.print(",\"farm_id\":"); jsonString(r.farmId);
  Serial.print(",\"plot_id\":"); jsonString(r.plotId);
  Serial.print(",\"plot_name\":"); jsonString(r.plotName);
  Serial.print(",\"device_id\":"); jsonString(r.deviceId);
}
void printReading(const MeasurementRecord& r, bool durable=true) {
  Serial.printf("{\"type\":\"%s\",\"protocol_version\":2,",r.full?"soil_measurement":"npk_measurement");
  printIdentity(r);
  Serial.printf(",\"firmware_version\":\"%s\",\"sequence\":%lu,\"uptime_ms\":%lu,"
                "\"started_uptime_ms\":%lu,\"timestamp\":null,\"clock_valid\":false,"
                "\"mode\":\"%s\",\"quality\":\"%s\",\"sync_status\":\"%s\","
                "\"attempts\":%u,\"raw\":{\"n\":%u,\"p\":%u,\"k\":%u",
                r.firmware,static_cast<unsigned long>(r.sequence),
                static_cast<unsigned long>(r.measuredAt),static_cast<unsigned long>(r.startedAt),
                r.full?"7in1":"npk",r.profileVerified?"sensor_read":"profile_unverified",
                cloudIdentities.owner(r.id)?"pending_firebase":"pending_bridge_ack",
                r.attempts,r.values[0],r.values[1],r.values[2]);
  if(r.full) Serial.printf(",\"moisture\":%u,\"temperature\":%u,\"ec\":%u,\"ph\":%u",
                          r.values[3],r.values[4],r.values[5],r.values[6]);
  else Serial.print(",\"moisture\":null,\"temperature\":null,\"ec\":null,\"ph\":null");
  Serial.print("},\"battery_voltage_mv\":");
  if(r.battery.valid()) Serial.print(r.battery.millivolts); else Serial.print("null");
  Serial.print(",\"cloud_owner_uid\":");
  const char* owner=cloudIdentities.owner(r.id);if(owner)jsonString(owner);else Serial.print("null");
  Serial.printf(",\"battery_status\":\"%s\",\"battery_sample_uptime_ms\":%lu",
                r.battery.enabled?batteryStateName(r.battery.state):"disabled",
                static_cast<unsigned long>(r.batterySampleAt));
  if(r.profileVerified) {
    Serial.printf(",\"n_mg_kg\":%.2f,\"p_mg_kg\":%.2f,\"k_mg_kg\":%.2f",
                  r.scaled[0],r.scaled[1],r.scaled[2]);
    if(r.full) Serial.printf(",\"soil_moisture\":%.2f,\"soil_temperature\":%.2f,\"ec_us_cm\":%.2f,\"ph\":%.2f",
                            r.scaled[3],r.scaled[4],r.scaled[5],r.scaled[6]);
  }
  Serial.printf(",\"durable\":%s}\n",durable?"true":"false");
}
void exportOutbox() {
  if(uiActivity("export")) return;
  if(waitingAck) { Serial.println("EXPORT_BUSY: awaiting current ACK");return; }
  if(!outbox.count && !(hasResult && lastSuccess && !lastDurable)) {
    waitingAck=false; showCurrentPage(); return;
  }
  if(!Serial) {
    syncTimedOut=true;navigation.setSending(false);showCurrentPage();return;
  }
  const uint32_t exportCount=outbox.count+(hasResult && lastSuccess && !lastDurable ? 1 : 0);
  Serial.printf("{\"type\":\"outbox_begin\",\"count\":%lu}\n",static_cast<unsigned long>(exportCount));
  for(uint32_t i=0;i<outbox.count;++i) printReading(outbox.records[i]);
  if(hasResult && lastSuccess && !lastDurable) printReading(lastResult,false);
  Serial.println("{\"type\":\"outbox_end\"}");
  waitingAck=true;syncTimedOut=false;exportStartedAt=millis();navigation.setSending(true);showCurrentPage();
}
void updateSyncTimeout() {
  if(!waitingAck || static_cast<uint32_t>(millis()-exportStartedAt)<kAckTimeoutMs) return;
  waitingAck=false;syncTimedOut=true;navigation.setSending(false);
  Serial.println("EXPORT_TIMEOUT: queue retained; no bridge ACK");
  if(navigation.page()==UiPage::Sync) showCurrentPage();
}
void measureOnce() {
  if(uiActivity("measure")) return;
  if(cloudPage!=CloudPage::Working || !selectedOwner[0] || !cloudState.paired || !sameField(selectedOwner,cloudState.ownerUid)) {
    Serial.println("MEASURE_BLOCKED: hubungkan alat dan pilih kebun Firebase terlebih dahulu.");showCurrentPage();return;
  }
  if(!navigation.canMeasure()) {
    Serial.println("MEASURE_BLOCKED: pilih dan konfirmasi demplot; fokus MULAI UKUR.");
    showCurrentPage(); return;
  }
  if(!storageOk || !identityStorageOk || outbox.count>=kOutboxCapacity) {
    display::notice(!storageOk || !identityStorageOk?"Penyimpanan bermasalah":"Antrean penuh",
                    !storageOk || !identityStorageOk?"Pengukuran diblokir agar data tidak hilang.":"Hubungkan Wi-Fi atau ekspor data lama lewat USB.");
    Serial.println("MEASURE_BLOCKED: storage unavailable or queue full."); return;
  }
  if(static_cast<uint32_t>(millis()-bootAt)<config::kSensorWarmupMs) {
    display::notice("Sensor baru menyala","Tunggu sebentar lalu klik MULAI UKUR lagi."); return;
  }
  MeasurementRecord record;
  // Also reset for Serial-triggered reads: a press held during Modbus must
  // be released before it can activate the next page.
  struct ResetInputs {
    ~ResetInputs() {
      button.reset(buttonPressed(),millis()); joystick.reset(millis()); joystickPolledAt=millis();
      idleFace.input(millis());
    }
  } resetInputs;
  // MAC + 64-bit random boot nonce + per-boot sequence; no fake wall clock.
  const uint64_t mac=ESP.getEfuseMac();
  char id[72];
  snprintf(id,sizeof(id),"%s-%04lx%08lx-%08lx%08lx-%lu",config::kDeviceId,
           static_cast<unsigned long>((mac>>32)&0xffff),static_cast<unsigned long>(mac&0xffffffff),
           static_cast<unsigned long>(bootNonce[0]),static_cast<unsigned long>(bootNonce[1]),
           static_cast<unsigned long>(++sequence));
  if(!record.identify(cloudPlots[navigation.plotIndex()],id) ||
     !copyField(record.deviceId,sizeof(record.deviceId),config::kDeviceId) ||
     !copyField(record.firmware,sizeof(record.firmware),config::kFirmwareVersion)) {
    display::notice("Identitas tidak valid","Periksa ID/nama pada konfigurasi katalog."); return;
  }
  record.full=navigation.full(); record.profileVerified=config::kProfileVerified;
  record.sequence=sequence; record.startedAt=millis();
  record.battery=batteryReading; record.batterySampleAt=batteryPolledAt;
  Serial.print("MEASUREMENT_START "); Serial.println(record.id);
  uint8_t code=ModbusMaster::ku8MBResponseTimedOut;
  for(uint8_t attempt=1;attempt<=config::kMaxAttempts;++attempt) {
    record.attempts=attempt; display::measuring(record,attempt);
    code=readSensor(record.values,record.full);
    if(code==ModbusMaster::ku8MBSuccess) {
      record.measuredAt=millis();
      record.scaled[0]=record.values[0]*config::kMgKgPerCount;
      record.scaled[1]=record.values[1]*config::kMgKgPerCount;
      record.scaled[2]=record.values[2]*config::kMgKgPerCount;
      record.scaled[3]=record.values[3]*config::kMoisturePerCount;
      record.scaled[4]=soilTemperatureC(record.values[4],config::kTemperaturePerCount);
      record.scaled[5]=record.values[5]*config::kEcPerCount;
      record.scaled[6]=record.values[6]*config::kPhPerCount;
      Outbox candidate=outbox;
      if(!stampCloudIdentity(record) || !candidate.push(record) || !commitOutbox(candidate)) {
        // Keep this just-read result in RAM for recovery; block subsequent I/O.
        lastResult=record; hasResult=lastSuccess=true; lastAcknowledged=false; lastDurable=false;
        navigation.showResult();
        printReading(record,false);
        Serial.println("{\"type\":\"storage_error\",\"durable\":false}");
        display::notice("Gagal menyimpan hasil","Jangan matikan alat; salin data lewat USB.");
        return;
      }
      lastResult=record; hasResult=lastSuccess=lastDurable=true; lastAcknowledged=false;lastCloudAcknowledged=false;
      waitingAck=false;syncTimedOut=false;navigation.setSending(false);navigation.showResult(); showCurrentPage();
      // Output is not an acknowledgment. Keep the durable queue intact.
      printReading(record); return;
    }
    Serial.printf("Percobaan %u/%u: %s (0x%02X)\n",attempt,config::kMaxAttempts,errorName(code),code);
    if(code<0x80) break;
    if(attempt<config::kMaxAttempts) delay(config::kRetryDelayMs);
  }
  Serial.printf("{\"type\":\"%s\",",record.full?"soil_error":"npk_error"); printIdentity(record);
  Serial.printf(",\"sequence\":%lu,\"uptime_ms\":%lu,\"quality\":\"read_failed\","
                "\"error\":\"%s\",\"modbus_code\":%u}\n",static_cast<unsigned long>(record.sequence),
                static_cast<unsigned long>(millis()),errorName(code),code);
  lastResult=record; hasResult=true; lastSuccess=false; lastError=code; lastAcknowledged=false;
  navigation.showError(); showCurrentPage();
}
void activate(const char* source) {
  if(uiActivity(source)) return;
  if(cloudPage!=CloudPage::Working){showCurrentPage();return;}
  const UiAction action=navigation.click();
  Serial.printf("UI_CLICK source=%s action=%u page=%s\n",source,static_cast<unsigned>(action),pageName(navigation.page()));
  handleUiAction(action);
}
void handleUiAction(UiAction action) {
  if(action==UiAction::SaveCount) {
    const uint8_t count=navigation.draftCount();
    // Separate key: reducing plot count never edits queued measurement identities.
    const bool saved=storageOk && (preferences.getUChar("plot-count",0)==count ||
      (preferences.putUChar("plot-count",count)==1 && preferences.getUChar("plot-count",0)==count));
    if(saved && navigation.confirmCount()) {
      Serial.printf("PLOT_COUNT_SAVED count=%u capacity=%u\n",count,navigation.capacity());showCurrentPage();
    } else {
      Serial.println("PLOT_COUNT_SAVE_FAILED: measurement remains blocked");
      display::notice("Gagal simpan jumlah","Gerakkan joystick lalu coba lagi.");
    }
  }
  else if(action==UiAction::Measure) measureOnce();
  else if(action==UiAction::Export) {cloud::refresh();showCurrentPage();}
  else if(action==UiAction::Redraw) showCurrentPage();
}
void acknowledge(const char* id) {
  Outbox candidate=outbox;
  if(!candidate.acknowledge(id)) { Serial.println("ACK_IGNORED: unknown measurement_id"); return; }
  if(!commitOutbox(candidate)) { Serial.println("ACK_NOT_SAVED: queue retained"); return; }
  if(hasResult && lastSuccess && sameField(lastResult.id,id)){lastAcknowledged=true;lastCloudAcknowledged=false;}
  waitingAck=false;
  syncTimedOut=false;navigation.setSending(false);
  Serial.print("{\"type\":\"bridge_acknowledged\",\"measurement_id\":"); jsonString(id); Serial.println("}");
  if(navigation.page()==UiPage::Sync || navigation.page()==UiPage::Result) showCurrentPage();
}
void diagnosticProbe(const char* line) {
  modbus_probe::Request request;
  if(!modbus_probe::parse(line,request)) {
    Serial.println("PROBE_IGNORED: use PROBE baud slave register count N|E|O (decimal; read-only 03)");return;
  }
  if(waitingAck) {Serial.println("PROBE_IGNORED: ACK pending");return;}
  if(uiActivity("probe")) {Serial.println("PROBE_IGNORED: wake only; resend command");return;}
  // Do not create a measurement, modify navigation, write NVS, or change the probe.
  const uint32_t format=request.parity=='E'?SERIAL_8E1:request.parity=='O'?SERIAL_8O1:SERIAL_8N1;
  if(config::kDirectionPin>=0) digitalWrite(config::kDirectionPin,LOW);
  sensorPort.end();sensorPort.begin(request.baud,format,config::kRxPin,config::kTxPin);
  delay(30);while(sensorPort.available()) sensorPort.read();
  const int idleBefore=digitalRead(config::kRxPin);
  uint8_t tx[8],rx[96];size_t used=0,total=0;
  modbus_probe::frame(request,tx);
  if(config::kDirectionPin>=0) {digitalWrite(config::kDirectionPin,HIGH);delayMicroseconds(100);}
  sensorPort.write(tx,sizeof(tx));sensorPort.flush(true);
  if(config::kDirectionPin>=0) digitalWrite(config::kDirectionPin,LOW);
  const uint32_t start=millis();uint32_t lastByte=start;
  modbus_probe::Response response;
  while(static_cast<uint32_t>(millis()-start)<2000) {
    while(sensorPort.available()) {
      const int value=sensorPort.read();if(value<0) break;
      ++total;if(used<sizeof(rx))rx[used++]=static_cast<uint8_t>(value);lastByte=millis();
    }
    response=modbus_probe::inspect(request,rx,used);
    if(response.valid && static_cast<uint32_t>(millis()-lastByte)>20) break;
    delay(1);
  }
  const uint32_t elapsed=millis()-start;
  const int idleAfter=digitalRead(config::kRxPin);
  sensorPort.end();sensorPort.begin(config::kSensorBaud,config::kSerialFormat,config::kRxPin,config::kTxPin);
  if(config::kDirectionPin>=0) digitalWrite(config::kDirectionPin,LOW);
  button.reset(buttonPressed(),millis());joystick.reset(millis());joystickPolledAt=millis();idleFace.input(millis());
  Serial.printf("{\"type\":\"modbus_probe\",\"baud\":%lu,\"slave\":%u,\"address\":%u,\"count\":%u,\"parity\":\"%c\",\"fn\":3,\"elapsed_ms\":%lu,\"rx_idle_before\":%d,\"rx_idle_after\":%d,\"rx_total\":%u,\"truncated\":%s,\"valid\":%s,\"exception\":%u,\"frame_offset\":%u,\"frame_length\":%u,\"tx_hex\":\"",
    static_cast<unsigned long>(request.baud),request.slave,request.address,request.count,request.parity,
    static_cast<unsigned long>(elapsed),idleBefore,idleAfter,static_cast<unsigned>(total),
    total>used?"true":"false",response.valid?"true":"false",response.exception,
    static_cast<unsigned>(response.offset),static_cast<unsigned>(response.length));
  for(uint8_t value:tx)Serial.printf("%02X",value);
  Serial.print("\",\"rx_hex\":\"");for(size_t i=0;i<used;++i)Serial.printf("%02X",rx[i]);
  Serial.println("\",\"restored\":true,\"sensor_settings_written\":false}");
}
void printHelp() {
  Serial.println("Alur: Wi-Fi > kode pemasangan aplikasi > kebun Firebase > jumlah/demplot > SIAP > SW.");
  Serial.println("Atur Wi-Fi dengan tools/configure_wifi.py melalui USB; password tidak dicetak.");
  Serial.println("HW504: atas/bawah=navigasi, kiri=kembali, kanan=pilih, SW=mulai ukur pada SIAP.");
  Serial.println("Jumlah dan demplot dikonfirmasi dengan KANAN. SW tidak memilih menu.");
  Serial.println("Hasil: atas/bawah mengganti halaman; kanan membuka menu hasil.");
  Serial.println("SIAP: kanan memilih mode/menu alat; SW mengukur dengan mode yang sudah dipilih.");
  Serial.println("Serial: s=SW, < > + -=arah, m=ukur jika lokasi sudah dikonfirmasi; c/j/b/h=diagnostik.");
  Serial.println("PROBE baud slave register count N|E|O: read-only 03 diagnostic; decimal; no NVS/cloud.");
  Serial.println("d=redraw/wake, r=reinit TFT; q=export USB; ACK <measurement_id> setelah penerima menyimpan data.");
}

void printConfig() {
  Serial.printf("\nMIKIKO Soil Tester v%s | %s\n",config::kFirmwareVersion,config::kDeviceId);
  Serial.printf("UI_TRACE=v2 reset_reason=%d uptime_ms=%lu page=%s renders=%lu\n",static_cast<int>(esp_reset_reason()),
                static_cast<unsigned long>(millis()),pageName(navigation.page()),static_cast<unsigned long>(renderCount));
  Serial.printf("IDLE_FACE active=%u idle_ms=%lu timeout_ms=60000 frames=%lu\n",idleFace.active(),
                static_cast<unsigned long>(idleFace.idleMs(millis())),static_cast<unsigned long>(robotFrameCount));
  Serial.printf("GPIO RX=%d TX=%d DE+/RE=%d SW=%d VRx=%d VRy=%d\n",config::kRxPin,config::kTxPin,
                config::kDirectionPin,config::kButtonPin,config::kJoystickXPin,config::kJoystickYPin);
  Serial.printf("TFT SCK=%d MOSI=%d CS=%d DC=%d RST=%d rot=%u SPI=%luHz\n",
                config::kTftSckPin,config::kTftMosiPin,config::kTftCsPin,config::kTftDcPin,
                config::kTftRstPin,config::kTftRotation,static_cast<unsigned long>(config::kTftSpiHz));
  Serial.printf("BATTERY enabled=%u gpio=%d calibration_ppm=%lu\n",config::kBatteryEnabled,config::kBatteryPin,
                static_cast<unsigned long>(config::kBatteryCalibrationPpm));
  Serial.printf("Modbus baud=%lu slave=%u fn=%02X profile_verified=%u\n",
                static_cast<unsigned long>(config::kSensorBaud),config::kSlaveId,config::kFunction,config::kProfileVerified);
  Serial.printf("CATALOG count=%u capacity=%u draft=%u setup_confirmed=%u label=%s confirmed=%u | OUTBOX count=%lu storage_ok=%u\n",
                navigation.plotCount(),navigation.capacity(),navigation.draftCount(),navigation.countConfirmed(),
                "Firebase / kebun terpilih",navigation.confirmed(),static_cast<unsigned long>(outbox.count),storageOk);
  Serial.printf("CLOUD project=%s configured=%u wifi=%u paired=%u catalog=%u farms=%u selected_farm=%s legacy_pending=%u\n",
                cloud_config::kProjectId,cloudState.configured,cloudState.wifi,cloudState.paired,cloudState.catalogReady,
                cloudState.farmCount,selectedFarm.id[0]?selectedFarm.id:"none",legacyPending());
  if(cloudPage==CloudPage::Working)for(uint8_t i=0;i<navigation.plotCount();++i)
    Serial.printf("PLOT %u farm=%s id=%s name=%s\n",i,cloudPlots[i].farmId,cloudPlots[i].id,cloudPlots[i].name);
  printHelp();
}
void pollConsole() {
  if(collectingAck && static_cast<uint32_t>(millis()-ackStartedAt)>2000) {
    collectingAck=false; ackLength=0; Serial.println("ACK_IGNORED: incomplete line");
  }
  for(uint8_t i=0;i<64 && Serial.available();++i) {
    const char c=static_cast<char>(Serial.read());
    if(collectingAck) {
      if(c=='\r') continue;
      if(c=='\n') {
        ackLine[ackLength]=0;
        if(!ackOverflow && strncmp(ackLine,"PROBE ",6)==0) diagnosticProbe(ackLine);
        else if(!ackOverflow && strncmp(ackLine,"ACK ",4)==0 && ackLength>4) acknowledge(ackLine+4);
        else if(!ackOverflow && strncmp(ackLine,"NET ",4)==0) {
          JsonDocument config;
          const bool parsed=!deserializeJson(config,ackLine+4);
          const char* ssid=parsed?config["ssid"]|"":"";
          const char* password=parsed?config["password"]|"":"";
          Serial.println(parsed && cloud::configure(ssid,password)?"NETWORK_CONFIG_ACCEPTED":"NETWORK_CONFIG_REJECTED");
          memset(ackLine,0,sizeof(ackLine));
        }
        else Serial.println("ACK_IGNORED: malformed line");
        collectingAck=false; ackLength=0;
      } else if(ackLength+1<sizeof(ackLine)) ackLine[ackLength++]=c;
      else ackOverflow=true;
      continue;
    }
    if(c=='A' || c=='P' || c=='N') {
      collectingAck=true; ackOverflow=false; ackLength=1; ackLine[0]=c; ackStartedAt=millis(); continue;
    }
    switch(c) {
      case 's': activate("serial"); break;
      case 'm': measureOnce(); break;
      case 'n': if(!uiActivity("serial")) {navigation.selectFull(false);showCurrentPage();}break;
      case 'a': if(!uiActivity("serial")) {navigation.selectFull(true);showCurrentPage();}break;
      case '<': navigateUi(JoystickDirection::Left,"serial",-1,-1); break;
      case '>': navigateUi(JoystickDirection::Right,"serial",-1,-1); break;
      case '+': navigateUi(JoystickDirection::Down,"serial",-1,-1); break;
      case '-': navigateUi(JoystickDirection::Up,"serial",-1,-1); break;
      case 'q': exportOutbox(); break;
      case 'c': printConfig(); break;
      case 'h': case '?': printHelp(); break;
      case 'b': updateBattery(true); break;
      case 'j': {
        int x,y; sampleJoystick(x,y);
        Serial.printf("UI_INPUT x_mv=%d y_mv=%d sw=%u center_x=%d center_y=%d\n",x,y,buttonPressed(),joystick.centerX(),joystick.centerY());
        break;
      }
      case 'd': if(!uiActivity("serial")) {display::invalidate();showCurrentPage();}break;
      case 'r': if(!uiActivity("serial")) {display::begin();showCurrentPage();}break;
      default: break;
    }
  }
}
}
void setup() {
  bootAt=millis(); bootNonce[0]=esp_random(); bootNonce[1]=esp_random();
  pinMode(config::kButtonPin,INPUT_PULLUP);
  if(config::kDirectionPin>=0) { digitalWrite(config::kDirectionPin,LOW); pinMode(config::kDirectionPin,OUTPUT); }
  initializeJoystick();
  if(config::kBatteryEnabled) {
    pinMode(config::kBatteryPin,INPUT); analogSetPinAttenuation(config::kBatteryPin,ADC_2_5db);
  }
  sensorPort.begin(config::kSensorBaud,config::kSerialFormat,config::kRxPin,config::kTxPin);
  sensor.begin(config::kSlaveId,sensorPort); sensor.preTransmission(beforeTransmission);
  sensor.postTransmission(afterTransmission); sensor.idle([](){delay(1);});
  loadOutbox();
  if(preferences.isKey("cloud-owner-v1")) {
    identityStorageOk=preferences.getBytes("cloud-owner-v1",&cloudIdentities,sizeof(cloudIdentities))==sizeof(cloudIdentities) && cloudIdentities.valid();
  }
  cloud::begin();display::begin();
  Serial.begin(config::kConsoleBaud);
  const uint32_t start=millis();
  while(!Serial && static_cast<uint32_t>(millis()-start)<1500) delay(5);
  printConfig(); updateBattery(true); showCurrentPage();
  button.reset(buttonPressed(),millis());
  idleFace.reset(millis());
}
void loop() {
  updateBattery();
  pollCloud();
  pollConsole();
  updateSyncTimeout();
  const bool pressed=button.update(buttonPressed(),millis());
  if(!idleFace.active() && buttonPressed()) idleFace.input(millis());
  if(pressed) {
    activate("sw");
    button.reset(buttonPressed(),millis()); joystick.reset(millis()); joystickPolledAt=millis();
  } else if(static_cast<uint32_t>(millis()-joystickPolledAt)>=config::kJoystickPollMs) {
    joystickPolledAt=millis();
    int x,y; sampleJoystick(x,y);
    if(!idleFace.active() && (x>joystick.centerX()+config::kJoystickEnterMv ||
       x<joystick.centerX()-config::kJoystickEnterMv || y>joystick.centerY()+config::kJoystickEnterMv ||
       y<joystick.centerY()-config::kJoystickEnterMv)) idleFace.input(millis());
    navigateUi(joystick.update(x,y,millis()),"joystick",x,y);
  }
  const uint32_t now=millis();
  if(config::kTftEnabled && idleFace.poll(now,waitingAck)) {
    robotFrameCount=0;robotRenderedAt=now-50;
    Serial.printf("IDLE_ENTER idle_ms=%lu page=%s focus=%u plot_index=%u\n",
                  static_cast<unsigned long>(idleFace.idleMs(now)),pageName(navigation.page()),
                  navigation.focus(),navigation.plotIndex());
  }
  if(idleFace.active() && static_cast<uint32_t>(now-robotRenderedAt)>=50) {
    robotRenderedAt=now;display::robotFace(robotPose(idleFace.elapsed(now)));++robotFrameCount;
  }
  delay(1);
}
