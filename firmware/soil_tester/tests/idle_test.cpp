#include "idle_face.h"
#include "ui_navigation.h"
#include "robot_raster.h"
#ifdef MIKIKO_HOST_FREESTANDING
#define TEST_MAIN extern "C" int mainCRTStartup()
#else
#define TEST_MAIN int main()
#endif
struct GuardedRaster { uint32_t before=0x12345678;RobotRaster image;uint32_t after=0x87654321; };
static GuardedRaster raster;
static uint32_t checksum(const RobotRaster& image) {
  uint32_t result=2166136261UL;
  for(size_t i=0;i<RobotRaster::kBytes;++i) result=(result^image.bits[i])*16777619UL;
  return result;
}
TEST_MAIN {
  IdleFace idle;idle.reset(100);
  if(idle.poll(60099) || !idle.poll(60100) || !idle.active() || idle.elapsed(60100)!=0) return 1;
  if(idle.poll(60101) || !idle.input(60101) || idle.active()) return 2;
  if(idle.poll(120100) || !idle.poll(120101)) return 3;
  idle.reset(500);idle.poll(90000,true);
  if(idle.active() || idle.poll(149999) || !idle.poll(150000)) return 4;
  idle.reset(0xfffff000UL);
  if(idle.poll(static_cast<uint32_t>(0xfffff000UL+59999)) ||
     !idle.poll(static_cast<uint32_t>(0xfffff000UL+60000))) return 5;

  UiNavigation ui(true,3);ui.confirmCount();ui.navigate(JoystickDirection::Down);ui.choose();
  if(!ui.canMeasure() || ui.plotIndex()!=1) return 6;
  idle.reset(0);idle.poll(60000);
  // The wake input must not execute UKUR or change page/focus/plot.
  UiAction action=UiAction::None;
  if(!idle.input(60001)) action=ui.click();
  if(action!=UiAction::None || !ui.canMeasure() || ui.plotIndex()!=1) return 7;
  if(!idle.input(60002)) action=ui.click();
  if(action!=UiAction::Measure) return 8;
  // Held input keeps postponing idle; diagnostic output need not call input().
  idle.reset(0);
  for(uint32_t now=0;now<120000;now+=20) {idle.input(now);if(idle.poll(now)) return 9;}
  if(idle.poll(179979) || !idle.poll(179980)) return 10;
  for(int i=0;i<9;++i) {
    RobotPose p;p.expression=static_cast<RobotExpression>(i);p.lookX=5;p.lookY=-2;
    raster.image.paint(p);
    if(raster.before!=0x12345678 || raster.after!=0x87654321) return 11;
    uint32_t cyan=0,white=0;
    for(int y=0;y<RobotRaster::kHeight;++y) for(int x=0;x<RobotRaster::kWidth;++x) {
      const uint8_t c=raster.image.pixel(x,y);if(c==1) ++cyan;if(c==2) ++white;
    }
    if(!cyan || !white || raster.image.pixel(0,0)!=0) return 12;
  }
  raster.image.paint(robotPose(0));const uint32_t a=checksum(raster.image);
  raster.image.paint(robotPose(1600));if(a==checksum(raster.image)) return 13;
  if(robotPose(3570).eyelid!=0 || robotPose(3800).eyelid!=100) return 14;
  if(robotPose(30000).expression!=RobotExpression::Neutral || robotPose(27000).expression!=RobotExpression::Cheerful) return 15;
  return 0;
}
