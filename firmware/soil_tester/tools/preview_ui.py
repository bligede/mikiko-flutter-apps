"""Render the actual display.cpp calls with a host GFX shim, not a hardware screenshot.

Windows + Android NDK LLVM + Pillow. No firmware is flashed or measurements sent.
Uses the same generated Vera font bitmaps and supplied icon masks as the TFT.
"""
import argparse
import ctypes
from pathlib import Path
import re
import subprocess
from PIL import Image, ImageDraw


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--llvm-bin", type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    llvm = args.llvm_bin
    if llvm is None:
        sdk = root.parents[4] / ".tools/android-sdk/ndk"
        llvm = next(iter(sorted(sdk.glob("*/toolchains/llvm/prebuilt/windows-x86_64/bin"), reverse=True)))
    out = root / "dist/ui-preview"
    out.mkdir(parents=True, exist_ok=True)
    (out / "Arduino.h").write_text("""#pragma once
#include <stdint.h>
#define SERIAL_8N1 0x800001c
#define HIGH 1
#define OUTPUT 1
inline void digitalWrite(int,int) {}
inline void pinMode(int,int) {}
""")
    (out / "stdio.h").write_text('#pragma once\n#include <stddef.h>\nextern "C" int _snprintf(char*,size_t,const char*,...);\n#define snprintf _snprintf\n')
    (out / "string.h").write_text('#pragma once\n#include <stddef.h>\nextern "C" size_t strlen(const char*);\n')
    (out / "SPI.h").write_text('#pragma once\nstruct SPIClass { void begin(int,int,int,int) {} }; extern SPIClass SPI;\n')
    (out / "Adafruit_ILI9341.h").write_text("""#pragma once
#include "SPI.h"
#include <stdint.h>
using Emit=void(*)(int,int,int,int,int,int,int,const char*);
extern Emit drawCommand;
struct Adafruit_ILI9341 {
  int cursorX,cursorY,color,size;
  Adafruit_ILI9341(SPIClass*,int,int,int) {}
  void begin(int) {} void setRotation(int) {} void setTextWrap(bool) {}
  void setTextColor(int c) {color=c;} void setTextSize(int s) {size=s;}
  void setCursor(int x,int y) {cursorX=x;cursorY=y;}
  void print(const char* s) {drawCommand(9,cursorX,cursorY,size,color,0,0,s);}
  void fillScreen(int c) {drawCommand(0,0,0,320,240,c,0,nullptr);}
  void fillRect(int x,int y,int w,int h,int c) {drawCommand(0,x,y,w,h,c,0,nullptr);}
  void fillRoundRect(int x,int y,int w,int h,int r,int c) {drawCommand(1,x,y,w,h,c,r,nullptr);}
  void drawRoundRect(int x,int y,int w,int h,int r,int c) {drawCommand(2,x,y,w,h,c,r,nullptr);}
  void drawLine(int x,int y,int a,int b,int c) {drawCommand(3,x,y,a,b,c,0,nullptr);}
  void drawFastVLine(int x,int y,int h,int c) {drawLine(x,y,x,y+h-1,c);}
  void drawFastHLine(int x,int y,int w,int c) {drawLine(x,y,x+w-1,y,c);}
  void startWrite() {} void endWrite() {}
  void writeFastHLine(int x,int y,int w,int c) {drawFastHLine(x,y,w,c);}
  void drawPixel(int x,int y,int c) {drawLine(x,y,x,y,c);}
  void drawBitmap(int x,int y,const uint8_t* bits,int w,int h,int color) {
    const int stride=(w+7)/8;
    for(int row=0;row<h;++row) for(int col=0;col<w;) {
      if(!(bits[row*stride+col/8] & (0x80>>(col%8)))) {++col;continue;}
      const int first=col++;
      while(col<w && (bits[row*stride+col/8] & (0x80>>(col%8)))) ++col;
      drawLine(x+first,y+row,x+col-1,y+row,color);
    }
  }
  void drawCircle(int x,int y,int r,int c) {drawCommand(4,x,y,r,c,0,0,nullptr);}
  void fillCircle(int x,int y,int r,int c) {drawCommand(5,x,y,r,c,0,0,nullptr);}
  void fillTriangle(int x,int y,int a,int b,int u,int v,int c) {
    drawCommand(6,x,y,a,b,u,v,nullptr); drawCommand(7,c,0,0,0,0,0,nullptr);
  }
  void drawTriangle(int x,int y,int a,int b,int u,int v,int c) {
    drawLine(x,y,a,b,c);drawLine(a,b,u,v,c);drawLine(u,v,x,y,c);
  }
};
""")
    (out / "preview.cpp").write_text("""#include "config.h"
#include "display.h"
#include "Adafruit_ILI9341.h"
SPIClass SPI; Emit drawCommand;
extern "C" { int _fltused=0; }
extern "C" __declspec(dllexport) void render_screen(Emit emit,int page) {
  drawCommand=emit;
  display::invalidate();
  BatteryReading battery; battery.enabled=true;battery.millivolts=3910;battery.state=BatteryState::Normal;
  if(page==13) {battery.millivolts=3420;battery.state=BatteryState::Low;}
  if(page==14) {battery.millivolts=0;battery.state=BatteryState::Unreadable;}
  display::battery(battery);
  MeasurementRecord r;
  r.identify({"farm-a","Zona A","CABAI BLOK A"},"PREVIEW-NOT-A-REAL-MEASUREMENT-12");
  r.sequence=12;r.measuredAt=15610;r.full=page!=6;r.profileVerified=page!=12;
  for(int i=0;i<7;++i) r.values[i]=65535;
  r.scaled[0]=42;r.scaled[1]=28;r.scaled[2]=165;r.scaled[3]=58;r.scaled[4]=27.4f;
  r.scaled[5]=1250;r.scaled[6]=6.4f;
  if(page==0) display::plots(1);
  if(page==1) display::plots(0);
  if(page==2) display::ready(plots::kItems[1],true,0);
  if(page==3) display::ready(plots::kItems[1],false,2);
  if(page==4) display::measuring(r,1);
  if(page==5 || page==6 || page==12) display::reading(r,0,false,true);
  if(page==7) display::sync(3,false,true,false,false,&r);
  if(page==8) display::sync(3,true,true,false,false,&r);
  if(page==9) display::sync(0,false,true,true,false,&r);
  if(page==10) display::sync(3,false,true,false,true,&r);
  if(page==11) display::error(r,0xe2,0);
  if(page==13 || page==14) display::batteryDetail();
  if(page==15) display::emptyResult(0);
  if(page==16) display::plots(0);
  if(page==17) display::resultMenu(r,0);
  if(page==18) display::info(1650,1650);
  if(page==19) {r.scaled[0]=65535;r.scaled[4]=-12.3f;display::reading(r,0,false,true);}
  if(page>=20 && page<29) {RobotPose p;p.expression=static_cast<RobotExpression>(page-20);display::robotFace(p);}
  if(page==36) display::deviceMenu(2);
  if(page==37) display::sync(3,false,true,false,false,&r,1);
  if(page==29) display::plotCount(3,plots::kCount);
  if(page==30) display::plotCount(plots::kCount,plots::kCount);
  if(page==31) display::plots(plots::kCount-1,plots::kCount);
  if(page==32 || page==33) {r.profileVerified=page==33;r.scaled[4]=-12.3f;display::reading(r,1,false,true);}
  if(page==34 || page==35) {
    r.profileVerified=false;
    const uint16_t samples[]={4,7,17,237,306,106,78};
    for(int i=0;i<7;++i)r.values[i]=samples[i];
    display::reading(r,page==35?1:0,false,true);
  }
  if(page==38) display::cloudConnection("Atur Wi-Fi melalui USB","",false,false);
  if(page==39) display::cloudConnection("Masukkan kode di aplikasi MIKIKO","ABCDEF123456",true,false);
  if(page==40) display::gardens("Kebun Kubu Mambal","Mambal, Badung",1,3,"Firebase tersambung; pilih kebun");
  if(page==41) display::gardens("","",0,0,"Buat kebun di aplikasi MIKIKO");
  if(page==42) display::cloudQueue("Wi-Fi terputus; hasil tetap disimpan",5,1);
  if(page==43) display::reading(r,0,true,true,true);
  if(page==44) {display::cloudContext("Kebun Kubu Mambal","Firebase tersambung",0);display::plotCount(6,26);display::cloudContext("","",0);}
}
extern "C" __declspec(dllexport) void render_robot_frame(Emit emit,unsigned elapsed,int reset) {
  drawCommand=emit;if(reset) display::invalidate();display::robotFace(robotPose(elapsed));
}
""")
    (out / "msvcrt.def").write_text("LIBRARY msvcrt.dll\nEXPORTS\n_snprintf\nstrlen\n")
    def run(*cmd):
        result=subprocess.run([str(v) for v in cmd], capture_output=True, text=True)
        if result.returncode: raise RuntimeError(result.stderr)
    run(llvm / "llvm-dlltool.exe", "-m", "i386:x86-64", "-d", out / "msvcrt.def", "-l", out / "msvcrt.lib")
    for source in (root / "src/display.cpp", out / "preview.cpp"):
        run(llvm / "clang++.exe", "--target=x86_64-pc-windows-msvc", "-std=c++11",
            "-ffreestanding", "-fno-exceptions", "-fno-rtti", "-fno-stack-protector", "-O1",
            "-I"+str(out), "-I"+str(root / "include"),
            "-DMIKIKO_IGNORE_LOCAL_CONFIG=1", "-DMIKIKO_RS485_RX_PIN=4", "-DMIKIKO_RS485_TX_PIN=5",
            "-DMIKIKO_RS485_DIR_PIN=6", "-DMIKIKO_BUTTON_PIN=7", "-DMIKIKO_TFT_CS_PIN=8",
            "-DMIKIKO_TFT_DC_PIN=10", "-DMIKIKO_BATTERY_ENABLED=1", "-DMIKIKO_BATTERY_PIN=3",
            "-DMIKIKO_SENSOR_BAUD=4800",
            "-DCONFIG_IDF_TARGET_ESP32C3=1", "-c", source, "-o", out / (source.stem+".obj"))
    run(llvm / "ld.lld.exe", "-flavor", "link", "/dll", "/noentry", "/nodefaultlib",
        "/out:"+str(out / "preview.dll"), out / "display.obj", out / "preview.obj", out / "msvcrt.lib")
    # Compile the true zero-entry catalog path separately for its empty state.
    run(llvm / "clang++.exe", "--target=x86_64-pc-windows-msvc", "-std=c++11",
        "-ffreestanding", "-fno-exceptions", "-fno-rtti", "-O1",
        "-I"+str(out), "-I"+str(root / "include"),
        "-DMIKIKO_IGNORE_LOCAL_CONFIG=1", "-DMIKIKO_PLOT_CATALOG=",
        "-DMIKIKO_RS485_RX_PIN=4", "-DMIKIKO_RS485_TX_PIN=5", "-DMIKIKO_RS485_DIR_PIN=6",
        "-DMIKIKO_BUTTON_PIN=7", "-DCONFIG_IDF_TARGET_ESP32C3=1",
        "-DMIKIKO_TFT_CS_PIN=8", "-DMIKIKO_TFT_DC_PIN=10", "-DMIKIKO_BATTERY_ENABLED=1", "-DMIKIKO_BATTERY_PIN=3",
        "-c", root / "src/display.cpp", "-o", out / "display-empty.obj")
    run(llvm / "ld.lld.exe", "-flavor", "link", "/dll", "/noentry", "/nodefaultlib",
        "/out:"+str(out / "preview-empty.dll"), out / "display-empty.obj", out / "preview.obj", out / "msvcrt.lib")
    def rgb(c):
        return ((c>>11)*255//31, ((c>>5)&63)*255//63, (c&31)*255//31)
    panels=[]
    callback_type=ctypes.CFUNCTYPE(None,*([ctypes.c_int]*7),ctypes.c_char_p)
    library=ctypes.CDLL(str(out / "preview.dll"))
    library.render_screen.argtypes=[callback_type,ctypes.c_int]
    empty_library=ctypes.CDLL(str(out / "preview-empty.dll"))
    empty_library.render_screen.argtypes=[callback_type,ctypes.c_int]
    names=["01-demplot","02-demplot-kosong","03-siap-7in1","04-siap-npk",
           "05-membaca","06-hasil-7in1","07-hasil-npk","08-menunggu","09-kirim-usb",
           "10-ack-usb","11-belum-terkirim","12-timeout","13-raw","14-baterai-rendah",
           "15-baterai-invalid","16-hasil-kosong","17-daftar-lokal","18-menu-hasil",
           "19-info","20-angka-panjang","21-robot-netral","22-robot-senang",
           "23-robot-wink","24-robot-penasaran","25-robot-fokus","26-robot-kaget",
           "27-robot-lelah","28-robot-sedih","29-robot-ceria",
           "30-jumlah-demplot","31-jumlah-maksimum","32-demplot-terakhir",
           "33-raw-lingkungan","34-lingkungan-negatif","35-raw-npk-contoh","36-raw-lingkungan-contoh","37-menu-alat","38-antrean-info",
           "39-wifi-setup","40-pairing-code","41-kebun-firebase","42-kebun-kosong","43-antrean-firebase","44-firebase-ack","45-jumlah-per-kebun"]
    bounds_issues=[]
    for page,name in enumerate(names):
        canvas=Image.new("RGB",(320,240)); draw=ImageDraw.Draw(canvas); triangle=[]
        def command(op,x,y,w,h,c,extra,s):
            if op in (0,1,2) and w>0 and h>0 and (x<0 or y<0 or x+w>320 or y+h>240):
                bounds_issues.append((name,op,x,y,w,h))
            if op in (0,1,2) and w>0 and h>0:
                box=(x,y,x+w-1,y+h-1)
                if op==0: draw.rectangle(box,fill=rgb(c))
                else: draw.rounded_rectangle(box,radius=extra,**({"fill":rgb(c)} if op==1 else {"outline":rgb(c)}))
            elif op==3: draw.line((x,y,w,h),fill=rgb(c))
            elif op in (4,5):
                draw.ellipse((x-w,y-w,x+w,y+w),**({"outline":rgb(h)} if op==4 else {"fill":rgb(h)}))
            elif op==6: triangle[:]=[(x,y),(w,h),(c,extra)]
            elif op==7: draw.polygon(triangle,fill=rgb(x))
        callback=callback_type(command)
        (empty_library if page==1 else library).render_screen(callback,page)
        canvas.save(out / (name+".png"))
        tile=Image.new("RGB",(640,510),(20,32,28))
        tile.paste(canvas.resize((640,480),Image.Resampling.NEAREST),(0,25))
        ImageDraw.Draw(tile).text((10,6),name+" / SIMULASI DATA",fill="white")
        panels.append(tile)
    if bounds_issues:
        raise RuntimeError(f"Drawing outside TFT bounds: {bounds_issues[:12]}")
    sheet=Image.new("RGB",(1920,510*((len(panels)+2)//3)),(20,32,28))
    for i,tile in enumerate(panels): sheet.paste(tile,((i%3)*640,(i//3)*510))
    sheet.save(out / "MIKIKO-TFT-preview.png")
    library.render_robot_frame.argtypes=[callback_type,ctypes.c_uint,ctypes.c_int]
    frames=[]
    canvas=Image.new("RGB",(320,240));draw=ImageDraw.Draw(canvas)
    callback=callback_type(command)
    for tick in range(0,30000,100):
        library.render_robot_frame(callback,tick,int(tick==0))
        frames.append(canvas.copy())
    frames[0].save(out / "MIKIKO-Robot-Face.gif",save_all=True,append_images=frames[1:],
                   duration=100,loop=0,optimize=True,disposal=1)
    print(out / "MIKIKO-TFT-preview.png")
    print(f"PASS {len(names)} actual screen renders stay inside 320x240 bounds")

if __name__=="__main__":
    main()
