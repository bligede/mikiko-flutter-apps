#pragma once
#include "measurement_record.h"

// Sidecar preserves the existing outbox ABI. Old records have no owner stamp
// and must never be silently attributed to the next account that pairs.
struct CloudStamp { char id[72] = {}, ownerUid[129] = {}; };
struct CloudIdentityStore {
  uint32_t magic = 0x4d4b4331, crc = 0;
  CloudStamp stamps[kOutboxCapacity];
  void seal() { crc = recordCrc(stamps, sizeof(stamps)); }
  bool valid() const { return magic == 0x4d4b4331 && crc == recordCrc(stamps, sizeof(stamps)); }
  const char* owner(const char* id) const {
    for (const auto& s : stamps) if (sameField(s.id,id)) return s.ownerUid;
    return nullptr;
  }
  bool stamp(const char* id,const char* uid,const Outbox& outbox) {
    if (owner(id)) return sameField(owner(id),uid);
    for (auto& s : stamps) {
      bool live=false;
      for(uint8_t i=0;i<outbox.count;++i) if(sameField(s.id,outbox.records[i].id)) live=true;
      if(!live) {
        s=CloudStamp{};
        return copyField(s.id,sizeof(s.id),id) && copyField(s.ownerUid,sizeof(s.ownerUid),uid);
      }
    }
    return false;
  }
};
