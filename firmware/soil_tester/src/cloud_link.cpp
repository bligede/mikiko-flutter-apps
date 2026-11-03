#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_system.h>
#include <mbedtls/sha256.h>
#include <time.h>
#include "cloud_link.h"
#include "cloud_config.h"
#include "google_roots.h"

namespace {
struct WifiCommand { char ssid[33],password[65]; };
struct StoredWifi {
  uint32_t magic=0x4d4b5731,crc=0;
  WifiCommand command{};
  void seal(){crc=recordCrc(&command,sizeof(command));}
  bool valid()const{return magic==0x4d4b5731 && crc==recordCrc(&command,sizeof(command)) && command.ssid[0] && command.ssid[32]==0 && command.password[64]==0;}
};
class BoundedBody : public Stream {
 public:
  String body;
  size_t write(uint8_t c) override {return body.length()<32768 && body.concat(static_cast<char>(c))?1:0;}
  size_t write(const uint8_t* p,size_t size) override {
    if(size>32768-body.length())return 0;
    return body.concat(reinterpret_cast<const char*>(p),size)?size:0;
  }
  int available()override{return 0;}int read()override{return -1;}int peek()override{return -1;}void flush()override{}
};
QueueHandle_t wifiQueue=nullptr,uploadQueue=nullptr,receiptQueue=nullptr;
portMUX_TYPE stateLock=portMUX_INITIALIZER_UNLOCKED;
CloudState sharedState;
bool refreshRequested=false;
Preferences credentials;
String ssid,password,idToken,refreshToken,deviceUid;
uint32_t tokenAt=0,pairAt=0,lastBinding=0,lastCatalog=0;
bool credentialStorage=false;

void publish(CloudState& s,const char* status=nullptr) {
  if(status) {strlcpy(s.status,status,sizeof(s.status));}
  portENTER_CRITICAL(&stateLock);
  s.revision=sharedState.revision+1;sharedState=s;
  portEXIT_CRITICAL(&stateLock);
}
String segment(const String& value) {
  String result;
  for(size_t i=0;i<value.length();++i) {
    const uint8_t c=value[i];
    if(isalnum(c)||c=='-'||c=='_'||c=='.'||c=='~')result+=static_cast<char>(c);
    else {char hex[4];snprintf(hex,sizeof(hex),"%%%02X",c);result+=hex;}
  }
  return result;
}
String documentRoot() {return String("projects/")+cloud_config::kProjectId+"/databases/(default)/documents/";}
String apiRoot() {return "https://firestore.googleapis.com/v1/"+documentRoot();}

int request(const String& url,const char* method,const String& body,JsonDocument& response,bool authorized=true,const char* contentType="application/json") {
  // TLS is verified against Google CA roots and a synchronized system clock.
  WiFiClientSecure client;client.setCACert(kGoogleRoots);client.setHandshakeTimeout(8);
  HTTPClient http;http.setConnectTimeout(8000);http.setTimeout(6000);
  if(!http.begin(client,url))return -1;
  http.addHeader("Content-Type",contentType);
  if(authorized)http.addHeader("Authorization","Bearer "+idToken);
  const int code=http.sendRequest(method,body);
  if(code>0 && http.getSize()>32768){http.end();return -2;}
  if(code>0) {
    // All endpoints used here return bounded JSON. Do not log responses/tokens.
    BoundedBody bounded;
    if(http.writeToStream(&bounded)<0 || (bounded.body.length() && deserializeJson(response,bounded.body))){http.end();return -2;}
  }
  http.end();
  if(authorized && code==401){idToken="";tokenAt=0;}
  return code;
}
void firestoreValue(JsonObject target,JsonVariantConst value) {
  if(value.isNull())target["nullValue"]=nullptr;
  else if(value.is<bool>())target["booleanValue"]=value.as<bool>();
  else if(value.is<long>() || value.is<unsigned long>())target["integerValue"]=value.as<String>();
  else if(value.is<double>())target["doubleValue"]=value.as<double>();
  else if(value.is<JsonObjectConst>()) {
    JsonObject fields=target["mapValue"]["fields"].to<JsonObject>();
    for(JsonPairConst p:value.as<JsonObjectConst>())firestoreValue(fields[p.key()].to<JsonObject>(),p.value());
  } else target["stringValue"]=value.as<String>();
}
int createDocument(const String& path,JsonDocument& data,const char* timestampField) {
  JsonDocument commit,response;
  JsonObject write=commit["writes"].add<JsonObject>();
  write["update"]["name"]=documentRoot()+path;
  JsonObject fields=write["update"]["fields"].to<JsonObject>();
  for(JsonPair p:data.as<JsonObject>())firestoreValue(fields[p.key()].to<JsonObject>(),p.value());
  JsonObject transform=write["updateTransforms"].add<JsonObject>();
  transform["fieldPath"]=timestampField;transform["setToServerValue"]="REQUEST_TIME";
  write["currentDocument"]["exists"]=false;
  String body;serializeJson(commit,body);
  String endpoint=apiRoot();endpoint.remove(endpoint.length()-1);
  return request(endpoint+":commit","POST",body,response);
}
bool storeString(const char* key,const String& value) {
  return credentialStorage && credentials.putString(key,value)>0 && credentials.getString(key)==value;
}
bool authenticate(CloudState& s) {
  if(idToken.length() && static_cast<uint32_t>(millis()-tokenAt)<3300000UL)return true;
  if(refreshToken.isEmpty() && deviceUid.length()){publish(s,"Token alat hilang; perlu pemulihan USB");return false;}
  JsonDocument data,response;String url,body;
  const bool refreshing=refreshToken.length()>0;
  if(refreshToken.length()) {
    body="grant_type=refresh_token&refresh_token="+segment(refreshToken);
    url=String("https://securetoken.googleapis.com/v1/token?key=")+cloud_config::kApiKey;
  } else {
    data["returnSecureToken"]=true;
    url=String("https://identitytoolkit.googleapis.com/v1/accounts:signUp?key=")+cloud_config::kApiKey;
  }
  if(!refreshing)serializeJson(data,body);
  if(request(url,"POST",body,response,false,refreshing?"application/x-www-form-urlencoded":"application/json")!=200) {publish(s,"Login Firebase gagal; coba ulang");return false;}
  const String uid=response[refreshing?"user_id":"localId"]|"";
  const String token=response[refreshing?"id_token":"idToken"]|"";
  const String refresh=response[refreshing?"refresh_token":"refreshToken"]|"";
  if(uid.isEmpty() || uid.length()>128 || token.isEmpty() || refresh.isEmpty() ||
     (deviceUid.length() && uid!=deviceUid)) {
    publish(s,"Respons identitas Firebase tidak valid");return false;
  }
  // Keep the issued identity in RAM even if NVS is full. Retrying a storage
  // failure must not create a new anonymous account every ten seconds.
  deviceUid=uid;refreshToken=refresh;
  if(!storeString("refresh",refresh) || !storeString("uid",uid)) {
    idToken="";
    publish(s,"Identitas alat gagal disimpan");return false;
  }
  deviceUid=uid;idToken=token;refreshToken=refresh;tokenAt=millis();return true;
}
void newPairCode(CloudState& s) {
  if(s.pairingCode[0]) {
    JsonDocument response;
    const int status=request(apiRoot()+"soilPairing/"+s.pairingCode,"DELETE","",response);
    if(status!=200 && status!=204 && status!=404){publish(s,"Pembaruan kode gagal; coba lagi");return;}
    s.pairingCode[0]=0;
  }
  char code[13];snprintf(code,sizeof(code),"%08lX%04lX",static_cast<unsigned long>(esp_random()),static_cast<unsigned long>(esp_random()&0xffff));
  JsonDocument data;data["deviceUid"]=deviceUid;
  if(createDocument(String("soilPairing/")+code,data,"createdAt")==200) {
    strlcpy(s.pairingCode,code,sizeof(s.pairingCode));pairAt=millis();
    publish(s,"Masukkan kode di aplikasi MIKIKO");
  } else publish(s,"Kode pairing gagal; periksa Firebase");
}
bool binding(CloudState& s) {
  JsonDocument response;
  const int status=request(apiRoot()+"soilDevices/"+deviceUid,"GET","",response);
  if(status==404) {
    const bool wasPaired=s.paired;
    s.paired=false;s.catalogReady=false;s.farmCount=0;s.ownerUid[0]=0;
    if(wasPaired || !s.pairingCode[0] || static_cast<uint32_t>(millis()-pairAt)>900000)newPairCode(s);
    else publish(s,"Masukkan kode di aplikasi MIKIKO");
    return false;
  }
  if(status!=200){publish(s,"Gagal memeriksa pemasangan alat");return false;}
  const char* uid=response["fields"]["ownerUid"]["stringValue"]|"";
  if(!copyField(s.ownerUid,sizeof(s.ownerUid),uid)){publish(s,"Identitas akun tidak valid");return false;}
  s.paired=true;s.pairingCode[0]=0;return true;
}
bool fetchFarms(CloudState& s) {
  JsonDocument response;
  const String path="users/"+segment(s.ownerUid)+"/farms";
  const int status=request(apiRoot()+path+"?pageSize=24&mask.fieldPaths=payload.id&mask.fieldPaths=payload.name&mask.fieldPaths=payload.location","GET","",response);
  if(status!=200){publish(s,"Daftar kebun gagal dimuat");return false;}
  if(response["nextPageToken"].is<const char*>()){s.catalogReady=false;publish(s,"Batas alat: 24 kebun per akun");return false;}
  CloudFarm farms[kCloudFarmCapacity];uint8_t count=0;
  for(JsonObject doc:response["documents"].as<JsonArray>()) {
    const String name=doc["name"]|"";const String id=name.substring(name.lastIndexOf('/')+1);
    JsonVariant p=doc["fields"]["payload"]["mapValue"]["fields"];
    const char* payloadId=p["id"]["stringValue"]|"";
    const char* title=p["name"]["stringValue"]|"";
    if(count>=kCloudFarmCapacity || id!=payloadId || !copyField(farms[count].id,sizeof(farms[count].id),payloadId) ||
       !copyField(farms[count].name,sizeof(farms[count].name),title)) {
      s.catalogReady=false;publish(s,"ID/nama kebun melebihi kapasitas alat");return false;
    }
    strlcpy(farms[count].location,p["location"]["stringValue"]|"",sizeof(farms[count].location));++count;
  }
  memcpy(s.farms,farms,sizeof(farms));s.farmCount=count;s.catalogReady=true;lastCatalog=millis();
  publish(s,count?"Firebase tersambung; pilih kebun":"Buat kebun di aplikasi MIKIKO");return true;
}
bool upload(const CloudUpload& message,CloudState& s) {
  const auto& r=message.record;
  if(!s.paired || !sameField(s.ownerUid,message.ownerUid))return false;
  JsonDocument payload,data;payload["protocol_version"]=3;
  payload["measurement_id"]=r.id;payload["farm_id"]=r.farmId;
  payload["plot_id"]=r.plotId;payload["plot_name"]=r.plotName;
  payload["device_id"]=r.deviceId;payload["firmware"]=r.firmware;
  payload["mode"]=r.full?"7in1":"npk";
  payload["quality"]=r.profileVerified?"sensor_read":"profile_unverified";
  payload["profile_verified"]=r.profileVerified;payload["clock_valid"]=false;payload["timestamp"]=nullptr;
  payload["uptime_ms"]=r.measuredAt;payload["sequence"]=r.sequence;
  if(r.battery.valid())payload["battery_mv"]=r.battery.millivolts;else payload["battery_mv"]=nullptr;
  const char* keys[]={"n","p","k","moisture","temperature","ec","ph"};
  for(uint8_t i=0;i<7;++i) {
    if(i<3 || r.full)payload["raw"][keys[i]]=r.values[i];else payload["raw"][keys[i]]=nullptr;
    if(r.profileVerified) {
      if(i<3 || r.full)payload["scaled"][keys[i]]=r.scaled[i];else payload["scaled"][keys[i]]=nullptr;
    }
  }
  String canonical;serializeJson(payload,canonical);
  uint8_t hash[32];mbedtls_sha256_ret(reinterpret_cast<const uint8_t*>(canonical.c_str()),canonical.length(),hash,0);
  char digest[65];for(uint8_t i=0;i<32;++i)snprintf(digest+i*2,3,"%02x",hash[i]);
  data["payload"].set(payload.as<JsonObject>());data["source"]="soil_tester";
  data["deviceUid"]=deviceUid;data["ownerUid"]=message.ownerUid;data["farmId"]=r.farmId;
  data["measurementId"]=r.id;data["payloadHash"]=digest;
  const String path="users/"+segment(message.ownerUid)+"/deviceMeasurements/"+segment(r.id);
  const int status=createDocument(path,data,"receivedAt");
  if(status==200){publish(s,"Hasil berhasil disimpan Firebase");return true;}
  if(status==409) {
    // Lost commit responses are safe to retry. A matching existing receipt
    // proves this exact immutable payload was already durably stored.
    JsonDocument existing;
    if(request(apiRoot()+path,"GET","",existing)==200) {
      JsonObject f=existing["fields"].as<JsonObject>();
      const bool match=sameField(f["payloadHash"]["stringValue"]|"",digest) &&
             sameField(f["measurementId"]["stringValue"]|"",r.id) &&
             sameField(f["deviceUid"]["stringValue"]|"",deviceUid.c_str()) &&
             sameField(f["ownerUid"]["stringValue"]|"",message.ownerUid);
      if(match)publish(s,"Hasil sudah tersimpan di Firebase");
      return match;
    }
  }
  publish(s,"Kirim gagal; hasil tetap di antrean");return false;
}
void worker(void*) {
  CloudState s;credentialStorage=credentials.begin("mikiko-net",false);
  if(!credentialStorage){publish(s,"Penyimpanan Wi-Fi bermasalah");vTaskDelete(nullptr);return;}
  StoredWifi saved;
  if(credentials.getBytes("wifi-v1",&saved,sizeof(saved))==sizeof(saved) && saved.valid()) {
    ssid=saved.command.ssid;password=saved.command.password;
  }
  refreshToken=credentials.getString("refresh");deviceUid=credentials.getString("uid");
  s.configured=!ssid.isEmpty();publish(s);
  uint32_t lastConnect=0,lastWork=0;bool started=false,wasWifi=false;
  for(;;) {
    WifiCommand command;
    if(xQueueReceive(wifiQueue,&command,0)==pdTRUE) {
      StoredWifi candidate,verify;candidate.command=command;candidate.seal();
      const String newSsid=command.ssid,newPassword=command.password;
      memset(&command,0,sizeof(command));
      if(credentials.putBytes("wifi-v1",&candidate,sizeof(candidate))==sizeof(candidate) &&
         credentials.getBytes("wifi-v1",&verify,sizeof(verify))==sizeof(verify) && verify.valid() && verify.crc==candidate.crc) {
        ssid=newSsid;password=newPassword;s.configured=true;started=false;
        WiFi.disconnect();publish(s,"Menghubungkan Wi-Fi...");
      }else publish(s,"Konfigurasi Wi-Fi gagal disimpan");
    }
    if(!s.configured){vTaskDelay(pdMS_TO_TICKS(100));continue;}
    if(WiFi.status()!=WL_CONNECTED) {
      s.wifi=false;
      if(!started || static_cast<uint32_t>(millis()-lastConnect)>30000) {
        WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);
        WiFi.begin(ssid.c_str(),password.c_str());started=true;lastConnect=millis();
        publish(s,"Menghubungkan Wi-Fi 2.4 GHz...");
      }else if(wasWifi)publish(s,"Wi-Fi terputus; hasil tetap disimpan");
      wasWifi=false;vTaskDelay(pdMS_TO_TICKS(200));continue;
    }
    s.wifi=true;
    if(!wasWifi){configTime(0,0,"time.google.com","pool.ntp.org");lastWork=millis()-30000;publish(s,"Menyinkronkan waktu untuk TLS...");}
    wasWifi=true;
    if(time(nullptr)<1735689600){vTaskDelay(pdMS_TO_TICKS(250));continue;}
    bool refresh=false;
    portENTER_CRITICAL(&stateLock);refresh=refreshRequested;refreshRequested=false;portEXIT_CRITICAL(&stateLock);
    if(refresh || static_cast<uint32_t>(millis()-lastWork)>10000) {
      lastWork=millis();
      if(authenticate(s)) {
        if(refresh || !lastBinding || static_cast<uint32_t>(millis()-lastBinding)>5000) {
          lastBinding=millis();
          if(binding(s) && (refresh || !s.catalogReady || static_cast<uint32_t>(millis()-lastCatalog)>60000))fetchFarms(s);
        }
      }
    }
    CloudUpload message;
    if(xQueueReceive(uploadQueue,&message,0)==pdTRUE) {
      CloudReceipt receipt;strlcpy(receipt.id,message.record.id,sizeof(receipt.id));
      receipt.confirmed=authenticate(s) && upload(message,s);
      xQueueSend(receiptQueue,&receipt,portMAX_DELAY);
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}
}
namespace cloud {
void begin() {
  wifiQueue=xQueueCreate(1,sizeof(WifiCommand));uploadQueue=xQueueCreate(1,sizeof(CloudUpload));receiptQueue=xQueueCreate(1,sizeof(CloudReceipt));
  if(!wifiQueue || !uploadQueue || !receiptQueue || xTaskCreate(worker,"mikiko-cloud",24576,nullptr,1,nullptr)!=pdPASS) {
    portENTER_CRITICAL(&stateLock);strlcpy(sharedState.status,"Task jaringan gagal dibuat",sizeof(sharedState.status));++sharedState.revision;portEXIT_CRITICAL(&stateLock);
  }
}
void snapshot(CloudState& state) {portENTER_CRITICAL(&stateLock);state=sharedState;portEXIT_CRITICAL(&stateLock);}
bool configure(const char* ssid,const char* password) {
  WifiCommand command{};
  if(!wifiQueue || !copyField(command.ssid,sizeof(command.ssid),ssid) || !password || strlen(password)>64 || (strlen(password)>0 && strlen(password)<8))return false;
  if(strlen(password)==64)for(uint8_t i=0;i<64;++i)if(!isxdigit(static_cast<unsigned char>(password[i])))return false;
  strlcpy(command.password,password,sizeof(command.password));
  const bool ok=xQueueSend(wifiQueue,&command,0)==pdTRUE;memset(&command,0,sizeof(command));return ok;
}
void refresh(){portENTER_CRITICAL(&stateLock);refreshRequested=true;portEXIT_CRITICAL(&stateLock);}
bool submit(const CloudUpload& message){return uploadQueue && xQueueSend(uploadQueue,&message,0)==pdTRUE;}
bool receipt(CloudReceipt& result){return receiptQueue && xQueueReceive(receiptQueue,&result,0)==pdTRUE;}
}
