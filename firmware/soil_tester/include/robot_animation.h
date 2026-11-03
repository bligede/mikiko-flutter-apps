#pragma once
#include <stdint.h>

// Cosmetic expressions, independent of sensor quality or delivery status.
enum class RobotExpression : uint8_t { Neutral,Happy,Wink,Curious,Focus,Surprised,Tired,Sad,Cheerful };
struct RobotPose {
  RobotExpression expression=RobotExpression::Neutral;
  int8_t lookX=0,lookY=0,bob=0;
  uint8_t eyelid=100;
};
inline RobotPose robotPose(uint32_t elapsed) {
  RobotPose p;
  const uint32_t cycle=elapsed%30000;
  if(cycle<5500) p.expression=RobotExpression::Neutral;
  else if(cycle<9000) p.expression=RobotExpression::Happy;
  else if(cycle<12000) p.expression=RobotExpression::Wink;
  else if(cycle<15500) p.expression=RobotExpression::Curious;
  else if(cycle<18000) p.expression=RobotExpression::Focus;
  else if(cycle<20500) p.expression=RobotExpression::Surprised;
  else if(cycle<23500) p.expression=RobotExpression::Tired;
  else if(cycle<26000) p.expression=RobotExpression::Sad;
  else p.expression=RobotExpression::Cheerful;
  const int8_t x[]={0,5,2,-5,-2,0},y[]={0,-2,2,0,-2,0};
  const uint32_t target=(elapsed/1500)%6,previous=(target+5)%6;
  const int blend=elapsed%1500<450?elapsed%1500:450;
  p.lookX=x[previous]+(x[target]-x[previous])*blend/450;
  p.lookY=y[previous]+(y[target]-y[previous])*blend/450;
  const int breath=(elapsed%4000)/500;
  p.bob=breath<4?breath-2:5-breath;
  const uint32_t blink=elapsed%4100;
  if(blink>=3450 && blink<3570) p.eyelid=100-(blink-3450)*100/120;
  else if(blink>=3570 && blink<3690) p.eyelid=(blink-3570)*100/120;
  return p;
}
