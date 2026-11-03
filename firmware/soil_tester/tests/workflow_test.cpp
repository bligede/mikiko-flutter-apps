#include "measurement_record.h"
#include "ui_navigation.h"
#ifdef MIKIKO_HOST_FREESTANDING
extern "C" { int _fltused=0; }
// NDK linker has no host C runtime. These also exercise the actual POD copies.
extern "C" void* memcpy(void* dest,const void* src,size_t n) {
  auto* d=static_cast<unsigned char*>(dest); auto* s=static_cast<const unsigned char*>(src);
  for(size_t i=0;i<n;++i) d[i]=s[i];
  return dest;
}
extern "C" void* memset(void* dest,int c,size_t n) {
  auto* d=static_cast<unsigned char*>(dest);
  for(size_t i=0;i<n;++i) d[i]=static_cast<unsigned char>(c);
  return dest;
}
#define TEST_MAIN extern "C" int mainCRTStartup()
#else
#define TEST_MAIN int main()
#endif
using D=JoystickDirection;
TEST_MAIN {
  UiNavigation empty(true,0);
  if(empty.click()!=UiAction::None || empty.choose()!=UiAction::None || empty.canMeasure())return 1;
  UiNavigation ui(true,5);
  if(ui.page()!=UiPage::PlotCount || ui.click()!=UiAction::None || ui.choose()!=UiAction::SaveCount || !ui.confirmCount())return 2;
  ui.navigate(D::Up);
  if(ui.plotIndex()!=4 || ui.click()!=UiAction::None || ui.choose()!=UiAction::Redraw || !ui.canMeasure())return 3;
  if(ui.choose()==UiAction::Measure || ui.click()!=UiAction::Measure)return 4;
  ui.navigate(D::Down);ui.choose();
  if(ui.full() || !ui.canMeasure() || ui.click()!=UiAction::Measure)return 5;
  ui.navigate(D::Up);ui.choose();if(!ui.full())return 6;
  ui.navigate(D::Up);ui.choose();
  if(ui.page()!=UiPage::DeviceMenu || ui.click()!=UiAction::None)return 7;
  // With no result the initial device-menu focus is the outbox.
  ui.choose();ui.navigate(D::Down);ui.choose();
  if(ui.page()!=UiPage::Info || ui.click()!=UiAction::None)return 8;
  ui.choose();if(ui.page()!=UiPage::Battery || ui.click()!=UiAction::None)return 9;
  ui.navigate(D::Left);ui.navigate(D::Left);
  if(ui.page()!=UiPage::Sync || ui.focus()!=1)return 10;
  ui.navigate(D::Up);ui.setSending(true);if(ui.choose()!=UiAction::None)return 26;
  ui.setSending(false);if(ui.choose()!=UiAction::Export || ui.click()!=UiAction::None)return 27;
  ui.navigate(D::Left);ui.navigate(D::Left);
  if(ui.page()!=UiPage::Ready || !ui.canMeasure())return 28;
  ui.showResult();if(ui.click()!=UiAction::None)return 29;
  ui.navigate(D::Down);if(ui.resultTab()!=1)return 30;
  ui.choose();if(ui.page()!=UiPage::ResultMenu)return 31;
  ui.choose();if(ui.page()!=UiPage::Ready || ui.plotIndex()!=4 || !ui.canMeasure())return 32;
  ui.showError();ui.choose();if(!ui.canMeasure())return 33;
  // A saved result stays frozen when selecting another location or reducing count.
  ui.showResult();ui.choose();ui.navigate(D::Down);ui.choose();
  ui.navigate(D::Down);ui.choose();if(ui.plotIndex()!=0)return 34;
  ui.navigate(D::Up);ui.choose(); // device menu
  ui.choose(); // prior result on index 4
  if(ui.page()!=UiPage::Result)return 35;
  ui.choose();ui.choose();
  if(ui.page()!=UiPage::Ready || ui.plotIndex()!=4)return 36;
  ui.navigate(D::Left);ui.navigate(D::Left);
  for(int i=0;i<9;++i)ui.navigate(D::Down);
  ui.confirmCount();ui.choose();ui.navigate(D::Up);ui.choose();ui.choose();ui.choose();ui.choose();
  if(ui.page()!=UiPage::Plots || ui.canMeasure())return 37;

  char plotId[]="Zona B",plotName[]="Bedengan B";
  PlotDefinition plot={"farm-a",plotId,plotName};
  MeasurementRecord first;
  if(!first.identify(plot,"tester-boot1-1")) return 12;
  first.values[0]=123; first.full=false; first.measuredAt=5000;
  // Record owns the snapshot: later renaming/selection cannot change it.
  plotId[5]='C'; plotName[0]='X';
  if(!sameField(first.plotId,"Zona B") || !sameField(first.plotName,"Bedengan B")) return 13;
  MeasurementRecord invalid;
  if(invalid.identify({"farm-a","","Bad"},"id") ||
     invalid.identify({"farm-a","ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-too-long","Bad"},"id")) return 14;
  static Outbox queue;
  if(!queue.push(first) || queue.push(first) || queue.acknowledge("unknown") || queue.count!=1) return 15;
  for(uint8_t i=1;i<kOutboxCapacity;++i) {
    MeasurementRecord next=first;
    next.id[0]='0'+i; next.plotId[5]='C'; next.values[0]=i;
    if(!queue.push(next)) return 16;
  }
  MeasurementRecord overflow=first; overflow.id[0]='X';
  if(queue.push(overflow) || queue.count!=kOutboxCapacity || queue.records[0].values[0]!=123) return 17;
  if(!queue.acknowledge(queue.records[3].id) || queue.count!=7 ||
     !sameField(queue.records[0].plotId,"Zona B") || queue.records[3].values[0]!=4) return 18;
  if(!queue.push(overflow) || queue.count!=8) return 19;
  static StoredOutbox stored; stored.data=queue; stored.seal();
  if(!stored.valid()) return 20;
  static StoredOutbox reboot; reboot=stored;
  if(!reboot.valid() || reboot.data.count!=8 || reboot.data.records[0].values[0]!=123 ||
     !sameField(reboot.data.records[0].id,"tester-boot1-1")) return 21;
  reboot.data.records[0].values[0]^=1;
  if(reboot.valid()) return 22;
  reboot=stored; reboot.bytes=0; if(reboot.valid()) return 23;
  reboot=stored; reboot.data.schema=2; reboot.seal(); if(reboot.valid()) return 24;
  reboot=stored; reboot.data.count=99; reboot.seal(); if(reboot.valid()) return 25;
  return 0;
}
