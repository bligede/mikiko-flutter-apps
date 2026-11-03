#include "modbus_probe.h"
#ifdef MIKIKO_HOST_FREESTANDING
#define TEST_MAIN extern "C" int mainCRTStartup()
#else
#define TEST_MAIN int main()
#endif
TEST_MAIN {
  using namespace modbus_probe;
  Request r;
  if(!parse("PROBE 4800 1 0 1 N",r) || r.baud!=4800 || r.count!=1) return 1;
  const char* invalid[]={"", "PROBE", "PROBE 9600 0 0 1 N", "PROBE 9600 248 0 1 N",
    "PROBE 9600 1 65536 1 N", "PROBE 9600 1 65535 2 N", "PROBE 9600 1 0 0 N",
    "PROBE 9600 1 0 8 N", "PROBE 9600 1 0 1 X", "PROBE 9600 1 0 1 N m",
    "PROBE 9600 1 0 1 NACK", "PROBE 999999999999999999999 1 0 1 N",
    "PROBE 9600 1 0 1", "PROBE 9600 1 0 1 N 06", "PROBE -9600 1 0 1 N"};
  for(unsigned i=0;i<sizeof(invalid)/sizeof(invalid[0]);++i) if(parse(invalid[i],r)) return 2;
  if(parse(nullptr,r)) return 3;
  if(!parse("PROBE 9600 1 0 1 N",r)) return 4;
  uint8_t tx[8];frame(r,tx);
  const uint8_t known[]={1,3,0,0,0,1,0x84,0x0a};
  for(unsigned i=0;i<8;++i) if(tx[i]!=known[i]) return 5;
  // An exact local TX echo must never count as a sensor response.
  if(inspect(r,tx,8).valid) return 6;
  const uint8_t good[]={1,3,2,0,10,0x38,0x43};
  if(!inspect(r,good,7).valid || inspect(r,good,6).valid) return 7;
  uint8_t bad[7];for(unsigned i=0;i<7;++i)bad[i]=good[i];bad[4]^=1;
  if(inspect(r,bad,7).valid) return 8;
  uint8_t noise[15]={0xff,0,0x55};for(unsigned i=0;i<7;++i)noise[3+i]=good[i];
  const Response found=inspect(r,noise,15);
  if(!found.valid || found.offset!=3 || found.length!=7 || found.exception) return 9;
  const uint8_t exception[]={1,0x83,2,0xc0,0xf1};
  if(!inspect(r,exception,5).valid || inspect(r,exception,5).exception!=2) return 10;
  r.slave=2;if(inspect(r,good,7).valid || inspect(r,exception,5).valid) return 11;
  r.slave=1;r.count=2;if(inspect(r,good,7).valid) return 12;
  if(!parse("PROBE 115200 247 65535 1 O  ",r) || r.slave!=247 || r.parity!='O') return 13;
  return 0;
}
