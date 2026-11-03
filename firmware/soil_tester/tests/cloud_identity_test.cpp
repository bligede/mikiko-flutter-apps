#include "cloud_identity.h"
#ifdef MIKIKO_HOST_FREESTANDING
#define TEST_MAIN extern "C" int mainCRTStartup()
extern "C" { int _fltused=0; }
extern "C" void* memcpy(void* d,const void* s,size_t n) {auto* p=static_cast<unsigned char*>(d);auto* q=static_cast<const unsigned char*>(s);while(n--)*p++=*q++;return d;}
extern "C" void* memset(void* d,int v,size_t n) {auto* p=static_cast<unsigned char*>(d);while(n--)*p++=static_cast<unsigned char>(v);return d;}
#else
#define TEST_MAIN int main()
#endif
TEST_MAIN {
  static Outbox queue;
  static CloudIdentityStore identities;
  MeasurementRecord old;old.identify({"farm-a","Zona A","Zona A"},"old-unpaired");
  if(!queue.push(old) || identities.owner(old.id))return 1;
  MeasurementRecord one;one.identify({"farm-b","demplot-01","Demplot 1"},"new-one");
  if(!identities.stamp(one.id,"owner-b",queue) || !queue.push(one))return 2;
  if(!sameField(identities.owner(one.id),"owner-b") || identities.owner(old.id))return 3;
  if(identities.stamp(one.id,"owner-c",queue))return 4;
  if(!identities.stamp(one.id,"owner-b",queue))return 5;
  identities.seal();if(!identities.valid())return 6;
  static CloudIdentityStore reboot;reboot=identities;
  if(!reboot.valid() || !sameField(reboot.owner(one.id),"owner-b"))return 7;
  reboot.stamps[0].ownerUid[0]^=1;if(reboot.valid())return 8;
  // Fill all stamp slots; a queued record's owner is never overwritten.
  for(uint8_t i=1;i<7;++i) {
    MeasurementRecord next=one;next.id[0]='0'+i;
    if(!identities.stamp(next.id,"owner-b",queue) || !queue.push(next))return 9;
  }
  if(queue.count!=8)return 10;
  MeasurementRecord extra=one;extra.id[0]='X';
  if(!queue.acknowledge(old.id) || !identities.stamp(extra.id,"owner-c",queue) || !queue.push(extra))return 11;
  if(identities.stamp("overflow","owner-c",queue))return 12;
  if(!queue.acknowledge(one.id) || !identities.stamp("replacement","owner-c",queue))return 13;
  if(identities.owner(old.id))return 14;
  return 0;
}
