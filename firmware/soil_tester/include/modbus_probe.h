#pragma once
#include <stddef.h>
#include <stdint.h>

// Serial-only diagnostic. The function code is fixed to 03: no writes/broadcasts.
namespace modbus_probe {
struct Request {
  uint32_t baud=9600;
  uint8_t slave=1;
  uint16_t address=0;
  uint8_t count=1;
  char parity='N';
};
inline bool supportedBaud(uint32_t b) {
  return b==1200 || b==2400 || b==4800 || b==9600 || b==19200 ||
         b==38400 || b==57600 || b==115200;
}
inline void spaces(const char*& p) { while(*p==' ' || *p=='\t') ++p; }
inline bool number(const char*& p,uint32_t& value) {
  spaces(p);value=0;
  if(*p<'0' || *p>'9') return false;
  while(*p>='0' && *p<='9') {
    const uint32_t digit=static_cast<uint32_t>(*p-'0');
    if(value>(115200UL-digit)/10) return false;
    value=value*10+digit;++p;
  }
  return *p==0 || *p==' ' || *p=='\t';
}
inline bool parse(const char* line,Request& request) {
  if(!line) return false;
  const char prefix[]="PROBE ";
  for(unsigned i=0;i<sizeof(prefix)-1;++i) {
    if(*line!=prefix[i]) return false;
    ++line;
  }
  uint32_t baud,slave,address,count;
  if(!number(line,baud) || !number(line,slave) ||
     !number(line,address) || !number(line,count)) return false;
  spaces(line);const char parity=*line;
  if(parity!='N' && parity!='E' && parity!='O') return false;
  ++line;spaces(line);
  if(*line || !supportedBaud(baud) || slave<1 || slave>247 ||
     address>65535 || count<1 || count>7 || address+count>65536) return false;
  request.baud=baud;request.slave=static_cast<uint8_t>(slave);
  request.address=static_cast<uint16_t>(address);
  request.count=static_cast<uint8_t>(count);request.parity=parity;return true;
}
inline uint16_t crc(const uint8_t* bytes,size_t size) {
  uint16_t value=0xffff;
  for(size_t i=0;i<size;++i) {
    value^=bytes[i];
    for(unsigned bit=0;bit<8;++bit)
      value=(value&1)?static_cast<uint16_t>((value>>1)^0xa001):value>>1;
  }
  return value;
}
inline void frame(const Request& r,uint8_t (&bytes)[8]) {
  bytes[0]=r.slave;bytes[1]=0x03;
  bytes[2]=r.address>>8;bytes[3]=r.address&0xff;
  bytes[4]=0;bytes[5]=r.count;
  const uint16_t sum=crc(bytes,6);bytes[6]=sum&0xff;bytes[7]=sum>>8;
}
struct Response {
  bool valid=false;
  uint8_t exception=0;
  size_t offset=0,length=0;
};
inline Response inspect(const Request& r,const uint8_t* bytes,size_t size) {
  Response result;
  for(size_t i=0;i+5<=size;++i) {
    if(bytes[i]!=r.slave) continue;
    const bool exception=bytes[i+1]==0x83;
    if(!exception && (bytes[i+1]!=0x03 || bytes[i+2]!=r.count*2)) continue;
    const size_t length=exception?5:static_cast<size_t>(5+r.count*2);
    if(size-i<length) continue;
    const uint16_t sum=crc(bytes+i,length-2);
    if(bytes[i+length-2]!=(sum&0xff) || bytes[i+length-1]!=(sum>>8)) continue;
    result.valid=true;result.exception=exception?bytes[i+2]:0;
    result.offset=i;result.length=length;return result;
  }
  return result;
}
} // namespace modbus_probe
