#include <cassert>
#include <cstdio>
#include "src/display/w4b_power_model.h"
int main(){using namespace W4BPower;
 Calibration c; assert(valid(c)); Raw r=decode(0x20,0,10);assert(r.usb&&!r.present); assert(displayedPercent(r,c,10)==-1);
 r=decode(0x08,1,10);r.mv=3800;r.gauge=81;assert(!r.usb&&r.present&&displayedPercent(r,c,10)==81);assert(correctedMv(r,c)==3800);
 c.source=VOLTAGE;assert(displayedPercent(r,c,10)==50);c.offset=100;assert(displayedPercent(r,c,10)==70);assert(displayedPercent(r,c,60011)==-1);assert(voltage14(0xcf,0xa0)==4000);
 int16_t off=0;assert(referenceOffset(r,10,3850,off)&&off==50);assert(!referenceOffset(r,10,4090,off));assert(!referenceOffset(r,60011,3850,off));
 uint16_t full=0;assert(!fullReference(r,c,10,full));r=decode(0x28,4,100);r.mv=4100;assert(fullReference(r,c,100,full)&&full==4200);r.charge=3;assert(!fullReference(r,c,100,full));
 c.source=GAUGE;r.gauge=255;assert(displayedPercent(r,c,100)==-1);r.gauge=100;assert(displayedPercent(r,c,100)==100);r.mv=0;assert(measuredMv(r)==-1);
 c.offset=201;assert(!valid(c));c.offset=-200;assert(valid(c));c.full=4251;assert(!valid(c));c.full=4200;assert(valid(c));
 assert(voltagePercent(3400,4200)==0&&voltagePercent(4200,4200)==100);for(int v=3401;v<=4300;++v)assert(voltagePercent(v,4200)>=voltagePercent(v-1,4200));
 r=decode(0x28,4,0xfffffff0u);assert(fresh(r,0x10u)); assert(wifiBars(-54)==4&&wifiBars(-67)==3&&wifiBars(-75)==2&&wifiBars(-85)==1&&wifiBars(-90)==0);
 puts("PASS: battery input, gauge, software calibration, stale readings, Wi-Fi bars");}
