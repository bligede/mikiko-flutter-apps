#include "config.h"
#include "display.h"
#if MIKIKO_TFT_ENABLED
#include <Adafruit_ILI9341.h>
#include <SPI.h>
#include <stdio.h>
#include <string.h>
#include "ui_assets.h"
#include "robot_raster.h"

namespace {
using namespace ui_assets;
Adafruit_ILI9341 tft(&SPI,config::kTftDcPin,config::kTftCsPin,config::kTftRstPin);
enum class Screen { None,PlotCount,Plots,Ready,Measuring,Reading,Raw,Menu,DeviceMenu,Error,Sync,Info,Battery,Empty,Notice,Robot,Connection,Gardens };
char cloudFarmName[64]={},cloudStatus[64]={};
Screen screen=Screen::None;
BatteryReading batteryReading;
uint8_t oldPlot=255,oldFocus=255,oldTab=255;
bool oldFull=false;
RobotRaster robotImages[2];
uint8_t nextRobotImage=0;
bool previousRobotValid=false;
constexpr uint16_t robotColors[]={0x0000,0x07ff,0xffff,0x02ad};

int width(const char* s,const Font& font=body) {
  int w=0;
  for(;s && *s;++s) {
    const uint8_t c=static_cast<uint8_t>(*s);
    w+=font.glyphs[(c>=32 && c<=126?c:'?')-32].advance;
  }
  return w;
}
void text(int x,int y,const char* s,uint16_t color=ink,const Font& font=body) {
  for(;s && *s;++s) {
    const uint8_t c=static_cast<uint8_t>(*s);
    const Glyph& g=font.glyphs[(c>=32 && c<=126?c:'?')-32];
    if(g.width && g.height) tft.drawBitmap(x+g.left,y+g.top,font.bits+g.offset,g.width,g.height,color);
    x+=g.advance;
  }
}
void fit(int x,int y,const char* s,int limit,uint16_t color=ink,const Font& font=body) {
  char buf[96];size_t n=0;int used=0;
  while(s && s[n] && n<sizeof(buf)-4) {
    char ch[2]={s[n],0};const int advance=width(ch,font);
    if(used+advance>limit) break;
    buf[n]=s[n];++n;used+=advance;
  }
  if(s && s[n]) {
    while(n && used+width("...",font)>limit) {
      char ch[2]={buf[--n],0};used-=width(ch,font);
    }
    buf[n++]='.';buf[n++]='.';buf[n++]='.';
  }
  buf[n]=0;text(x,y,buf,color,font);
}
void center(int y,const char* s,uint16_t color=ink,const Font& font=body) {
  const int w=width(s,font);
  fit(w<=300?(320-w)/2:10,y,s,300,color,font);
}
void icon(const uint8_t* bitmap,int x,int y,uint16_t color=green) {
  tft.drawBitmap(x,y,bitmap,16,16,color);
}
void card(int x,int y,int w,int h,uint16_t fill=paper,uint16_t border=line) {
  tft.fillRoundRect(x,y,w,h,6,fill);tft.drawRoundRect(x,y,w,h,6,border);
}
void focus(int x,int y,int w,int h,bool dark=false) {
  tft.drawRoundRect(x,y,w,h,6,green);tft.drawRoundRect(x+1,y+1,w-2,h-2,5,green);
  tft.fillRoundRect(x+3,y+4,3,h-8,1,lime);
  (void)dark;
}
void pill(int x,int y,int w,const char* s,uint16_t fill,uint16_t color) {
  tft.fillRoundRect(x,y,w,20,5,fill);
  fit(x+(w-width(s,small))/2,y+5,s,w-8,color,small);
}
void drawBattery() {
  tft.fillRect(241,0,79,34,forest);
  uint16_t color=lime;
  if(batteryReading.state==BatteryState::Low) color=0xff08;
  if(batteryReading.state==BatteryState::Critical || !batteryReading.valid()) color=0xfbd2;
  icon(batteryReading.valid()?icon_battery:icon_battery_low,245,9,color);
  char s[16];
  if(config::kBatteryEnabled && batteryReading.valid())
    snprintf(s,sizeof(s),"%lu.%02luV",static_cast<unsigned long>(batteryReading.millivolts/1000),
             static_cast<unsigned long>((batteryReading.millivolts%1000)/10));
  else snprintf(s,sizeof(s),"--.--V");
  text(265,12,s,paper,small);
}
bool frame(Screen next,const char* title) {
  if(screen==next) return false;
  screen=next;oldPlot=oldFocus=255;
  tft.fillScreen(cream);tft.fillRect(0,0,320,34,forest);
  icon(icon_leaf,9,9,lime);text(31,12,"MIKIKO",paper,brand);
  fit(96,12,cloudFarmName[0]?cloudFarmName:title,141,paper,body);drawBattery();return true;
}
void footer(const char* hint) {
  tft.fillRect(0,220,320,20,forest);
  const int x=width(hint,small)<=300?(320-width(hint,small))/2:10;
  fit(x,225,hint,300,paper,small);
}
void strip(const char* name,const char* id,int y=40,int h=37,bool locked=true) {
  card(10,y,300,h);icon(icon_plot,19,y+10,green);
  fit(43,y+8,name,locked?181:254,ink,title);
  if(locked) pill(235,y+9,64,"DIPILIH",pale,green);
  (void)id;
}
void button(int x,int y,int w,int h,const char* title,bool focused,bool primary=false) {
  card(x,y,w,h,primary?forest:paper,primary?forest:line);
  if(focused) focus(x,y,w,h,primary);
  const Font& font=primary && width(title,ui_assets::title)<w-18?ui_assets::title:label;
  const int left=width(title,font)<w-18?x+(w-width(title,font))/2:x+9;
  fit(left,y+(h-font.height)/2+2,title,w-18,primary?paper:green,font);
}
void plotRow(uint8_t i,uint8_t start,uint8_t selectedIndex,const PlotDefinition* items) {
  const int y=76+(i-start)*46;const bool selectedRow=i==selectedIndex;
  card(10,y,300,40,selectedRow?pale:paper,selectedRow?green:line);
  if(selectedRow) focus(10,y,300,40);
  icon(icon_plot,22,y+12,selectedRow?green:muted);
  fit(48,y+11,items[i].name,223,ink,title);
  icon(icon_right,282,y+12,selectedRow?green:muted);
}
void modeRow(int y,bool full,bool selectedMode,bool focused) {
  card(10,y,300,30,selectedMode?pale:paper,selectedMode?green:line);
  if(focused) focus(10,y,300,30);
  icon(full?icon_sensor:icon_leaf,21,y+7,selectedMode?green:muted);
  text(44,y+8,full?"7-IN-1":"NPK",ink,label);
  text(126,y+10,full?"Semua parameter":"Nutrisi utama",muted,small);
  if(selectedMode) icon(icon_check,282,y+7,green);
}
void resultStrip(const MeasurementRecord& r,int y=40) {
  card(10,y,300,28);icon(icon_plot,18,y+6,green);
  fit(41,y+7,r.plotName,158,ink,label);
}
void summaryBadge(const MeasurementRecord& r,bool ack,bool durable,bool cloud=false) {
  pill(205,44,97,ack?(cloud?"FIREBASE OK":"ACK USB"):durable?"TERSIMPAN":"RAM SAJA",
       ack?pale:amberbg,ack?green:amber);(void)r;
}
void valueText(int x,int y,float val,int decimals,int maxWidth) {
  char s[32];snprintf(s,sizeof(s),"%.*f",decimals,static_cast<double>(val));
  const Font& f=width(s,value)<=maxWidth?value:width(s,title)<=maxWidth?title:label;
  fit(x,y,s,maxWidth,ink,f);
}
void metric(int x,int y,const char* name,const uint8_t* bitmap,const MeasurementRecord& r,unsigned index) {
  card(x,y,144,59);icon(bitmap,x+9,y+8,green);text(x+30,y+9,name,muted,body);
  const char* units[]={"mg/kg","mg/kg","mg/kg","%","C","mS/cm","pH"};
  const char* unit=r.profileVerified?units[index]:"RAW";
  text(x+135-width(unit,small),y+11,unit,r.profileVerified?green:amber,small);
  if(r.profileVerified) {
    const float val=index==5?r.scaled[index]/1000.0f:r.scaled[index];
    valueText(x+12,y+30,val,index==6 || index==5?2:1,120);
  } else {
    char s[24];snprintf(s,sizeof(s),"%u",static_cast<unsigned>(r.values[index]));
    text(x+12,y+30,s,ink,value);
  }
}
void nutrientRow(int y,unsigned index,const MeasurementRecord& r) {
  card(10,y,300,38,index==0?pale:paper);
  const char* names[]={"NITROGEN","FOSFOR","KALIUM"};const char* symbols[]={"N","P","K"};
  tft.fillCircle(29,y+19,12,green2);text(23,y+13,symbols[index],paper,label);
  text(50,y+5,names[index],ink,label);
  text(50,y+24,r.profileVerified?"mg/kg":"RAW",r.profileVerified?muted:amber,small);
  char s[32];
  if(r.profileVerified)snprintf(s,sizeof(s),"%.0f",static_cast<double>(r.scaled[index]));
  else snprintf(s,sizeof(s),"%u",static_cast<unsigned>(r.values[index]));
  const Font& f=width(s,value)<=133?value:title;
  fit(296-width(s,f),y+5,s,133,ink,f);
}
}

namespace display {
void invalidate() { screen=Screen::None; }
void robotFace(const RobotPose& pose) {
  if(screen!=Screen::Robot) {
    screen=Screen::Robot;previousRobotValid=false;nextRobotImage=0;
    tft.fillScreen(0x0000);
    // Beveled neon frame stays static while the face moves inside it.
    const int xs[]={22,298,312,312,298,22,8,8,22};
    const int ys[]={8,8,22,218,232,232,218,22,8};
    for(int i=0;i<8;++i) {
      tft.drawLine(xs[i],ys[i],xs[i+1],ys[i+1],robotColors[1]);
      tft.drawLine(xs[i]+1,ys[i]+1,xs[i+1]+1,ys[i+1]+1,robotColors[1]);
    }
    tft.drawRoundRect(13,13,295,215,13,robotColors[3]);
    tft.fillRect(36,6,28,4,robotColors[1]);tft.fillRect(257,6,27,4,robotColors[1]);
    tft.fillRoundRect(119,217,83,19,5,0x0000);tft.drawRoundRect(119,217,83,19,5,robotColors[1]);
    text(160-width("MIKIKO",brand)/2,223,"MIKIKO",robotColors[1],brand);
  }
  RobotRaster& current=robotImages[nextRobotImage];
  const RobotRaster& previous=robotImages[1-nextRobotImage];
  current.paint(pose);
  tft.startWrite();
  for(int y=0;y<RobotRaster::kHeight;++y) {
    for(int x=0;x<RobotRaster::kWidth;) {
      const uint8_t c=current.pixel(x,y);
      if((previousRobotValid && c==previous.pixel(x,y)) || (!previousRobotValid && c==0)) {++x;continue;}
      const int first=x++;
      while(x<RobotRaster::kWidth && current.pixel(x,y)==c &&
            (!previousRobotValid || current.pixel(x,y)!=previous.pixel(x,y))) ++x;
      tft.writeFastHLine(24+first,32+y,x-first,robotColors[c]);
    }
  }
  tft.endWrite();previousRobotValid=true;nextRobotImage=1-nextRobotImage;
}
void begin() {
  digitalWrite(config::kTftCsPin,HIGH);pinMode(config::kTftCsPin,OUTPUT);
  SPI.begin(config::kTftSckPin,-1,config::kTftMosiPin,config::kTftCsPin);
  tft.begin(config::kTftSpiHz);tft.setRotation(config::kTftRotation);tft.setTextWrap(false);
  screen=Screen::None;tft.fillScreen(cream);
}
void battery(const BatteryReading& r) {
  const bool changed=r.valid()!=batteryReading.valid() || r.state!=batteryReading.state ||
                     (r.valid() && r.millivolts/10!=batteryReading.millivolts/10);
  batteryReading=r;
  if(changed && screen!=Screen::Robot) {drawBattery();if(screen==Screen::Battery) batteryDetail();}
}
void plotCount(uint8_t draft,uint8_t maximum) {
  const bool fresh=frame(Screen::PlotCount,"PERSIAPAN");
  if(fresh) {
    text(12,44,"JUMLAH DEMPLOT",ink,title);
    fit(12,71,cloudFarmName[0]?cloudFarmName:"Atur jumlah lokasi pengukuran",296,muted,body);
    card(10,95,300,78,pale,green);focus(10,95,300,78);
    tft.fillTriangle(267,115,279,115,273,105,green);
    tft.fillTriangle(267,151,279,151,273,161,green);
    button(10,190,300,27,"KANAN: SIMPAN",false,true);
    footer("ATAS + BAWAH - | KANAN SIMPAN");
  }
  if(fresh || oldFocus!=draft) {
    tft.fillRect(37,104,213,61,pale);
    char s[16];snprintf(s,sizeof(s),"%u",draft);
    text(144-width(s,hero)/2,110,s,green,hero);
    tft.fillRect(10,177,300,12,cream);
    snprintf(s,sizeof(s),"1 - %u demplot",maximum);center(177,s,muted,small);oldFocus=draft;
  }
}
void plots(uint8_t selectedIndex,uint8_t count,const PlotDefinition* items) {
  const bool fresh=frame(Screen::Plots,"PILIH DEMPLOT");
  if(count>::plots::kCount)count=::plots::kCount;
  if(!count) {
    if(!fresh)return;
    center(80,"DEMPLOT BELUM ADA",ink,title);
    center(119,"Isi katalog lokasi pada firmware.",muted,body);
    center(153,"Pengukuran belum tersedia.",amber,label);
    footer("> INFO ALAT");return;
  }
  if(selectedIndex>=count)selectedIndex=0;
  if(fresh) {
    text(12,44,"PILIH DEMPLOT",ink,title);
    fit(12,66,cloudFarmName[0]?cloudFarmName:"KIRI: ubah jumlah",296,muted,small);
    footer("ATAS/BAWAH | KANAN PILIH");
  }
  const uint8_t start=(selectedIndex/3)*3;
  const bool changed=oldPlot==255 || oldPlot/3!=selectedIndex/3;
  if(changed)tft.fillRect(9,75,302,133,cream);
  for(uint8_t i=start;i<count && i<start+3;++i)
    if(changed || i==selectedIndex || i==oldPlot)plotRow(i,start,selectedIndex,items);
  tft.fillRect(229,44,81,23,cream);char s[24];snprintf(s,sizeof(s),"%u / %u",selectedIndex+1,count);
  text(309-width(s,label),47,s,green,label);oldPlot=selectedIndex;
}
void ready(const PlotDefinition& plot,bool full,uint8_t selectedFocus) {
  const bool fresh=frame(Screen::Ready,"SIAP MENGUKUR");
  if(fresh) {
    strip(plot.name,plot.id);footer("KANAN PILIH | SW UKUR | KIRI KEMBALI");
    button(10,155,300,33,"SW: MULAI UKUR",false,true);
  }
  if(fresh || full!=oldFull || oldFocus<2 || selectedFocus<2) {
    modeRow(83,true,full,selectedFocus==0);modeRow(118,false,!full,selectedFocus==1);
  }
  if(fresh || oldFocus==2 || selectedFocus==2)button(10,194,300,23,"MENU ALAT",selectedFocus==2);
  oldFocus=selectedFocus;oldFull=full;
}
void measuring(const MeasurementRecord& r,uint8_t attempt) {
  const bool fresh=frame(Screen::Measuring,"PENGUKURAN");
  if(fresh) {
    strip(r.plotName,r.plotId);center(94,"MEMBACA SENSOR",ink,title);
    tft.fillCircle(160,137,19,pale);icon(icon_sensor,152,129,green);
    center(168,"Jaga probe tetap stabil",ink,label);
    footer("TUNGGU PEMBACAAN SELESAI");
  }
  tft.fillRect(10,194,300,20,cream);char s[48];
  snprintf(s,sizeof(s),"Percobaan %u/%u | %s",attempt,config::kMaxAttempts,r.full?"7-IN-1":"NPK");
  center(197,s,blue,body);
}
void reading(const MeasurementRecord& r,uint8_t tab,bool acknowledged,bool durable,bool cloudConfirmed) {
  if(!r.full)tab=0;
  if(oldTab!=tab && (screen==Screen::Raw || screen==Screen::Reading))invalidate();
  const bool fresh=frame(r.profileVerified?Screen::Reading:Screen::Raw,r.profileVerified?"HASIL UKUR":"HASIL RAW");
  if(!fresh) {summaryBadge(r,acknowledged,durable,cloudConfirmed);return;}
  oldTab=tab;resultStrip(r);summaryBadge(r,acknowledged,durable,cloudConfirmed);
  text(12,73,r.profileVerified?"SATUAN SENSOR":"RAW - SATUAN BELUM VALID",r.profileVerified?muted:amber,small);
  if(tab)text(213,73,"2 / 2",green,small);
  else text(264,73,r.full?"1 / 2":"1 / 1",green,small);
  if(!tab)for(unsigned i=0;i<3;++i)nutrientRow(88+i*43,i,r);
  else {
    metric(10,88,"LEMBAP",icon_water,r,3);metric(166,88,"SUHU",icon_temp,r,4);
    metric(10,153,"EC",icon_ec,r,5);metric(166,153,"pH",icon_ph,r,6);
  }
  footer(r.full?"ATAS/BAWAH HAL | KANAN MENU":"KANAN MENU | KIRI KEMBALI");
}
void resultMenu(const MeasurementRecord& r,uint8_t selectedFocus) {
  const bool fresh=frame(Screen::Menu,"MENU HASIL");
  if(fresh){resultStrip(r);footer("ATAS/BAWAH | KANAN PILIH");}
  const char* titles[]={"UKUR LAGI","PILIH DEMPLOT","STATUS KIRIM"};
  const char* subtitles[]={"Demplot yang sama","Ganti lokasi pengukuran","Lihat antrean di alat"};
  const uint8_t* icons[]={icon_measure,icon_plot,icon_upload};
  for(uint8_t i=0;i<3;++i) {
    if(!fresh && i!=oldFocus && i!=selectedFocus)continue;
    const int y=77+i*47;const bool active=i==selectedFocus;
    card(10,y,300,42,active?pale:paper,active?green:line);if(active)focus(10,y,300,42);
    icon(icons[i],22,y+12,green);text(47,y+7,titles[i],ink,label);
    text(47,y+26,subtitles[i],muted,small);icon(icon_right,282,y+12,muted);
  }
  oldFocus=selectedFocus;
}

void deviceMenu(uint8_t selectedFocus) {
  const bool fresh=frame(Screen::DeviceMenu,"MENU ALAT");
  if(fresh){text(12,47,"MENU ALAT",ink,title);footer("ATAS/BAWAH | KANAN PILIH");}
  const char* labels[]={"HASIL TERAKHIR","ANTREAN HASIL","INFO & BATERAI"};
  const char* details[]={"Lihat pengukuran tersimpan","Status pengiriman Firebase","Pengaturan dan status alat"};
  const uint8_t* icons[]={icon_sensor,icon_upload,icon_battery};
  for(uint8_t i=0;i<3;++i) {
    if(!fresh && i!=oldFocus && i!=selectedFocus)continue;
    const int y=77+i*47;const bool active=i==selectedFocus;
    card(10,y,300,42,active?pale:paper,active?green:line);if(active)focus(10,y,300,42);
    icon(icons[i],22,y+12,green);text(47,y+7,labels[i],ink,label);
    text(47,y+26,details[i],muted,small);icon(icon_right,282,y+12,muted);
  }
  oldFocus=selectedFocus;
}
void error(const MeasurementRecord& r,uint8_t code,uint8_t selectedFocus) {
  const bool fresh=frame(Screen::Error,"GANGGUAN SENSOR");
  if(fresh) {
    strip(r.plotName,r.plotId);icon(icon_alert,152,91,red);
    center(120,code==0xe2?"SENSOR TIMEOUT":"BACA GAGAL",red,title);
    center(150,"Periksa kabel A/B dan suplai.",ink,body);
    char s[40];snprintf(s,sizeof(s),"Kode 0x%02X | Antrean tetap tersimpan",code);center(172,s,muted,small);
    footer("ATAS/BAWAH | KANAN PILIH");
  }
  button(10,193,146,24,"COBA LAGI",selectedFocus==0,true);
  button(164,193,146,24,"DEMPLOT",selectedFocus==1);
}
void emptyResult(uint8_t selectedFocus) {
  const bool fresh=frame(Screen::Empty,"HASIL UKUR");
  if(fresh) {
    tft.fillCircle(160,85,21,graybg);icon(icon_sensor,152,77,muted2);
    center(126,"BELUM ADA HASIL",ink,title);center(161,"Pilih demplot lalu lakukan UKUR.",muted,body);
    footer("ATAS/BAWAH | KANAN PILIH");
  }
  button(10,191,146,26,"UKUR LAGI",selectedFocus==0,true);
  button(164,191,146,26,"DEMPLOT",selectedFocus==1);
}
void sync(uint8_t count,bool waiting,bool storageOk,bool acknowledged,bool timedOut,const MeasurementRecord* r,uint8_t selectedFocus) {
  frame(Screen::Sync,"STATUS KIRIM");tft.fillRect(0,35,320,185,cream);
  if(r)resultStrip(*r);else center(49,"Tidak ada hasil tersimpan",muted,body);
  const bool ack=acknowledged && !count;
  const uint16_t color=!storageOk || timedOut?red:ack?green:waiting?blue:amber;
  tft.fillCircle(160,99,19,!storageOk || timedOut?redbg:ack?pale:waiting?bluebg:amberbg);
  icon(!storageOk?icon_alert:timedOut?icon_cloud_off:ack?icon_check:waiting?icon_upload:icon_clock,152,91,color);
  center(129,!storageOk?"GAGAL MENYIMPAN":timedOut?"BELUM TERKIRIM":ack?"DITERIMA USB":waiting?"MENUNGGU ACK USB":count?"TERSIMPAN DI ALAT":"ANTREAN KOSONG",color,title);
  char text[48];snprintf(text,sizeof(text),"%u hasil dalam antrean",count);center(159,text,ink,label);
  center(178,ack?"Status cloud belum diverifikasi.":"Hasil dipertahankan sampai ada ACK.",muted,small);
  button(10,192,146,25,waiting?"TUNGGU ACK":"KIRIM USB",selectedFocus==0);
  button(164,192,146,25,"INFO ALAT",selectedFocus==1);
  footer("ATAS/BAWAH | KANAN PILIH | KIRI");
}
void info(int x,int y) {
  if(!frame(Screen::Info,"INFO ALAT"))return;
  char s[80];snprintf(s,sizeof(s),"MIKIKO v%s",config::kFirmwareVersion);text(12,47,s,ink,title);
  fit(12,78,config::kDeviceId,296,green,label);
  snprintf(s,sizeof(s),"RS485 %lu baud | ID %u",static_cast<unsigned long>(config::kSensorBaud),config::kSlaveId);text(12,107,s,muted,body);
  snprintf(s,sizeof(s),"RX %d / TX %d / DIR %d / SW %d",config::kRxPin,config::kTxPin,config::kDirectionPin,config::kButtonPin);fit(12,134,s,296,muted,body);
  snprintf(s,sizeof(s),"Joystick %d / %d mV",x,y);text(12,161,s,muted,body);
  text(12,191,config::kProfileVerified?"Profil sensor terverifikasi":"RAW: satuan belum valid",amber,label);
  footer("KIRI KEMBALI | KANAN BATERAI");
}
void batteryDetail() {
  frame(Screen::Battery,"BATERAI");tft.fillRect(0,35,320,185,cream);
  const bool valid=config::kBatteryEnabled && batteryReading.valid();
  const bool normal=valid && batteryReading.state==BatteryState::Normal;
  const uint16_t color=normal?green:valid?amber:red;
  icon(valid?icon_battery_low:icon_alert,152,65,color);
  center(103,!config::kBatteryEnabled?"MONITOR NONAKTIF":!valid?"BATERAI TIDAK VALID":normal?"BATERAI NORMAL":"BATERAI RENDAH",color,title);
  char s[40];if(valid)snprintf(s,sizeof(s),"%lu.%02lu V",static_cast<unsigned long>(batteryReading.millivolts/1000),static_cast<unsigned long>((batteryReading.millivolts%1000)/10));
  else snprintf(s,sizeof(s),"--.-- V");
  center(144,s,ink,value);
  center(190,valid?batteryStateLabel(batteryReading.state):"Periksa divider dan sambungan ADC.",muted,body);
  footer("KIRI KEMBALI");
}
void notice(const char* heading,const char* detail) {
  screen=Screen::None;frame(Screen::Notice,"PERHATIAN");
  tft.fillCircle(160,78,21,amberbg);icon(icon_alert,152,70,amber);
  center(116,heading,ink,title);
  // Wrap long notices instead of shrinking the already-readable type.
  const char* p=detail;int y=157;
  for(unsigned row=0;row<3 && *p;++row,y+=19) {
    char s[96];unsigned n=0,lastSpace=0;
    while(p[n] && n<sizeof(s)-1) {
      s[n]=p[n];s[n+1]=0;if(width(s,body)>292)break;
      if(p[n]==' ')lastSpace=n;
      ++n;
    }
    if(p[n] && lastSpace)n=lastSpace;
    if(!n)break;
    s[n]=0;center(y,s,muted,body);p+=n;while(*p==' ')++p;
  }
  footer("GERAKKAN JOYSTICK UNTUK KEMBALI");
}
void cloudContext(const char* farmName,const char* status,uint8_t) {
  cloudFarmName[0]=cloudStatus[0]=0;
  copyField(cloudFarmName,sizeof(cloudFarmName),farmName);
  copyField(cloudStatus,sizeof(cloudStatus),status);
}
void cloudQueue(const char* status,uint8_t total,uint8_t legacy) {
  invalidate();frame(Screen::Sync,"KIRIM FIREBASE");
  text(12,47,"ANTREAN FIREBASE",ink,title);
  card(10,80,300,65,pale,green);
  char s[64];snprintf(s,sizeof(s),"%u hasil tersimpan di alat",total);
  center(96,s,green,label);center(123,"Dikirim otomatis saat online",muted,body);
  fit(12,160,status,296,ink,body);
  if(legacy){snprintf(s,sizeof(s),"%u data lama: ekspor lewat USB",legacy);center(189,s,amber,body);}
  else center(189,"Aman dimatikan setelah hasil disimpan",muted,small);
  footer("KIRI KEMBALI | KANAN COBA LAGI");
}
void cloudConnection(const char* status,const char* code,bool wifi,bool paired) {
  invalidate();frame(Screen::Connection,"KONEKSI ALAT");
  text(12,47,"HUBUNGKAN ALAT",ink,title);
  card(10,79,300,44,wifi?pale:paper,wifi?green:line);
  icon(wifi?icon_cloud_check:icon_cloud_off,22,93,wifi?green:amber);
  text(49,94,wifi?"Wi-Fi tersambung":"Wi-Fi belum tersambung",ink,label);
  if(code && *code) {
    center(133,"Kode pemasangan di aplikasi",muted,body);
    char spaced[18];snprintf(spaced,sizeof(spaced),"%.4s %.4s %.4s",code,code+4,code+8);
    center(158,spaced,green,title);
    center(187,"Pengaturan > Perangkat Soil Tester",muted,small);
    fit(12,203,status,296,muted,small);
  } else {
    center(140,paired?"MENGAMBIL KEBUN":wifi?"MENGHUBUNGKAN FIREBASE":"ATUR WI-FI MELALUI USB",green,label);
    fit(12,179,status,296,muted,body);
    if(!wifi)center(199,"Jaringan 2.4 GHz dengan akses internet",muted,small);
  }
  footer("KANAN: COBA LAGI | SW BELUM AKTIF");
}
void gardens(const char* name,const char* location,uint8_t selected,uint8_t count,const char* status) {
  invalidate();frame(Screen::Gardens,"PILIH KEBUN");
  text(12,46,"LOKASI KEBUN",ink,title);
  char s[28];snprintf(s,sizeof(s),"%u / %u",count?selected+1:0,count);
  text(309-width(s,label),49,s,green,label);
  if(count) {
    card(10,85,300,79,pale,green);focus(10,85,300,79);
    icon(icon_plot,23,103,green);fit(49,101,name,245,ink,title);
    fit(23,136,location && *location?location:"Kebun dari Firebase",273,muted,body);
    fit(12,185,status,296,muted,body);
  }else {
    center(109,"KEBUN BELUM TERSEDIA",amber,label);
    center(143,"Buat/sinkronkan kebun di aplikasi.",muted,body);
    fit(12,185,status,296,muted,small);
  }
  footer("ATAS/BAWAH | KANAN PILIH | KIRI WIFI");
}
}
#else
namespace display {
void invalidate() {}
void robotFace(const RobotPose&) {}
void begin() {}
void battery(const BatteryReading&) {}
void plotCount(uint8_t,uint8_t) {}
void plots(uint8_t,uint8_t,const PlotDefinition*) {}
void cloudConnection(const char*,const char*,bool,bool) {}
void gardens(const char*,const char*,uint8_t,uint8_t,const char*) {}
void cloudContext(const char*,const char*,uint8_t) {}
void ready(const PlotDefinition&,bool,uint8_t) {}
void info(int,int) {}
void measuring(const MeasurementRecord&,uint8_t) {}
void reading(const MeasurementRecord&,uint8_t,bool,bool,bool) {}
void cloudQueue(const char*,uint8_t,uint8_t) {}
void error(const MeasurementRecord&,uint8_t,uint8_t) {}
void resultMenu(const MeasurementRecord&,uint8_t) {}
void deviceMenu(uint8_t) {}
void emptyResult(uint8_t) {}
void sync(uint8_t,bool,bool,bool,bool,const MeasurementRecord*,uint8_t) {}
void batteryDetail() {}
void notice(const char*,const char*) {}
}
#endif
