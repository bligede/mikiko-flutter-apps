#pragma once
#include <stdint.h>
#include <stddef.h>
#include "robot_animation.h"

// Four-color face region, not a 16-bit full-screen framebuffer. Two buffers
// consume 23,936 bytes; changed pixel runs are sent to the panel without erase.
class RobotRaster {
 public:
  static constexpr int kWidth=272,kHeight=176,kStride=kWidth/4;
  static constexpr size_t kBytes=kStride*kHeight;
  enum Color : uint8_t { Black=0,Cyan=1,White=2,Glow=3 };
  uint8_t bits[kBytes] = {};
  uint8_t pixel(int x,int y) const {
    return (bits[y*kStride+x/4]>>(6-2*(x%4)))&3;
  }
  void clear() { for(size_t i=0;i<kBytes;++i) bits[i]=0; }
  void paint(const RobotPose& p) {
    clear();
    const int b=p.bob;
    const auto e=p.expression;
    for(int side=0;side<2;++side) {
      const int cx=side?188:84;
      if(e==RobotExpression::Happy || e==RobotExpression::Cheerful) {
        quad(cx-19,65+b,cx,35+b,cx+19,65+b,4,Cyan);
      } else if(e==RobotExpression::Sad) {
        quad(cx-18,56+b,cx,83+b,cx+18,56+b,4,Cyan);
      } else if(e==RobotExpression::Wink && side==1) {
        quad(cx-20,65+b,cx,43+b,cx+20,65+b,4,Cyan);
      } else {
        const int rx=e==RobotExpression::Curious?20:16;
        const int ry=(e==RobotExpression::Curious?24:27)*p.eyelid/100;
        const int ex=cx+p.lookX,ey=66+p.lookY+b;
        if(ry<4) line(ex-rx,ey,ex+rx,ey,3,Cyan);
        else {
          ellipse(ex,ey,rx+2,ry+2,Glow);ellipse(ex,ey,rx,ry,Cyan);
          ellipse(ex,ey,rx-5,ry>7?ry-5:1,Black);
          if(p.eyelid>55) ellipse(ex-5,ey-ry/2,3,4,White);
        }
        if(e==RobotExpression::Focus || e==RobotExpression::Tired) {
          rect(cx-25,32+b,50,e==RobotExpression::Tired?35:28,Black);
          line(cx-16,60+b,cx+16,60+b,2,Cyan);
        }
      }
      if(e==RobotExpression::Focus) {
        line(cx-22,side?31+b:16+b,cx+22,side?16+b:31+b,3,Cyan);
      } else if(e==RobotExpression::Tired || e==RobotExpression::Sad) {
        quad(cx-20,side?14+b:29+b,cx,26+b,cx+20,side?29+b:14+b,3,Cyan);
      } else if(e==RobotExpression::Curious && side==0) {
        quad(cx-22,22+b,cx,28+b,cx+19,11+b,3,Cyan);
      } else quad(cx-21,24+b,cx,5+b,cx+21,24+b,3,Cyan);
    }
    // Rounded white nose, independent of eye movement.
    ellipse(136,105+b,11,3,White);triangle(125,105+b,147,105+b,136,118+b,White);
    if(e==RobotExpression::Happy) {
      quad(104,125+b,119,144+b,136,133+b,3,Cyan);
      quad(136,133+b,153,144+b,168,125+b,3,Cyan);
      quad(115,138+b,136,177+b,157,138+b,3,Cyan);
      quad(124,151+b,136,142+b,148,151+b,2,Glow);
    } else if(e==RobotExpression::Curious || e==RobotExpression::Surprised) {
      ellipse(136,144+b,e==RobotExpression::Curious?9:12,13,Cyan);
      ellipse(136,144+b,e==RobotExpression::Curious?5:8,9,Black);
    } else if(e==RobotExpression::Focus) line(112,140+b,160,140+b,3,Cyan);
    else if(e==RobotExpression::Tired || e==RobotExpression::Sad) {
      quad(113,150+b,136,122+b,159,150+b,3,Cyan);
      if(e==RobotExpression::Tired) line(116,150+b,156,150+b,2,Cyan);
    } else if(e==RobotExpression::Cheerful) {
      quad(105,130+b,136,168+b,167,130+b,4,Cyan);
    } else {
      quad(105,128+b,118,149+b,136,135+b,3,Cyan);
      quad(136,135+b,154,149+b,167,128+b,3,Cyan);
    }
    if(e==RobotExpression::Curious) {
      quad(223,79+b,240,66+b,241,84+b,3,Cyan);
      quad(241,84+b,239,92+b,229,95+b,3,Cyan);line(229,95+b,228,100+b,3,Cyan);
      ellipse(227,112+b,3,3,Cyan);
    }
    if(e==RobotExpression::Happy || e==RobotExpression::Surprised) {
      line(38,109+b,49,117+b,3,Cyan);line(33,128+b,47,128+b,3,Cyan);line(38,146+b,49,139+b,3,Cyan);
      line(223,117+b,234,109+b,3,Cyan);line(225,128+b,239,128+b,3,Cyan);line(223,139+b,234,146+b,3,Cyan);
    }
    if(e==RobotExpression::Wink) {
      line(220,30+b,224,19+b,3,Cyan);line(231,39+b,242,32+b,3,Cyan);line(233,51+b,245,50+b,3,Cyan);
    }
    if(e==RobotExpression::Sad) {
      triangle(229,101+b,220,120+b,238,120+b,Cyan);ellipse(229,121+b,9,10,Cyan);
      triangle(229,109+b,224,120+b,234,120+b,Black);ellipse(229,121+b,5,6,Black);
    }
    if(e==RobotExpression::Cheerful) {
      ellipse(225,139+b,19,19,Cyan);ellipse(225,139+b,16,16,Black);
      line(217,139+b,223,146+b,3,Cyan);line(223,146+b,235,132+b,3,Cyan);
    }
  }
 private:
  void dot(int x,int y,uint8_t c) {
    if(x<0 || x>=kWidth || y<0 || y>=kHeight) return;
    uint8_t& value=bits[y*kStride+x/4];const int shift=6-2*(x%4);
    value=(value&~(3<<shift))|(c<<shift);
  }
  void rect(int x,int y,int w,int h,uint8_t c) {
    for(int yy=y;yy<y+h;++yy) for(int xx=x;xx<x+w;++xx) dot(xx,yy,c);
  }
  void ellipse(int cx,int cy,int rx,int ry,uint8_t c) {
    if(rx<1 || ry<1) return;
    for(int y=-ry;y<=ry;++y) for(int x=-rx;x<=rx;++x)
      if(x*x*ry*ry+y*y*rx*rx<=rx*rx*ry*ry) dot(cx+x,cy+y,c);
  }
  void line(int x0,int y0,int x1,int y1,int radius,uint8_t c) {
    const int dx=x1>x0?x1-x0:x0-x1,dy=-(y1>y0?y1-y0:y0-y1);
    const int sx=x0<x1?1:-1,sy=y0<y1?1:-1;int err=dx+dy;
    for(;;) {
      ellipse(x0,y0,radius,radius,c);if(x0==x1 && y0==y1) break;
      const int e=2*err;if(e>=dy) {err+=dy;x0+=sx;}if(e<=dx) {err+=dx;y0+=sy;}
    }
  }
  void quad(int x0,int y0,int cx,int cy,int x1,int y1,int radius,uint8_t c) {
    int px=x0,py=y0;
    for(int t=1;t<=20;++t) {
      const int u=20-t,x=(u*u*x0+2*u*t*cx+t*t*x1)/400,y=(u*u*y0+2*u*t*cy+t*t*y1)/400;
      line(px,py,x,y,radius,c);px=x;py=y;
    }
  }
  void triangle(int ax,int ay,int bx,int by,int cx,int cy,uint8_t c) {
    const int minX=ax<bx?(ax<cx?ax:cx):(bx<cx?bx:cx);
    const int maxX=ax>bx?(ax>cx?ax:cx):(bx>cx?bx:cx);
    const int minY=ay<by?(ay<cy?ay:cy):(by<cy?by:cy);
    const int maxY=ay>by?(ay>cy?ay:cy):(by>cy?by:cy);
    for(int y=minY;y<=maxY;++y) for(int x=minX;x<=maxX;++x) {
      const int a=(bx-ax)*(y-ay)-(by-ay)*(x-ax),b=(cx-bx)*(y-by)-(cy-by)*(x-bx),d=(ax-cx)*(y-cy)-(ay-cy)*(x-cx);
      if((a>=0 && b>=0 && d>=0)||(a<=0 && b<=0 && d<=0)) dot(x,y,c);
    }
  }
};
