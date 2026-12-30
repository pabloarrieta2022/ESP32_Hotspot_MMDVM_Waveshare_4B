#pragma once
#include <stdint.h>
// AXP2101 telemetry and user-side calibration. Pure integer math, no task/heap.
namespace W4BPower {
enum Source : uint8_t { GAUGE=0, VOLTAGE=1 };
struct Calibration {
 uint16_t tag=0x4250;
 int16_t offset=0; // mV, corrects the displayed ADC reading only
 uint16_t full=4200; // voltage reference only, NOT a charging setpoint
 uint8_t source=GAUGE, reserved=0;
};
inline bool valid(const Calibration& c) {return c.tag==0x4250&&c.offset>=-200&&c.offset<=200&&c.full>=4050&&c.full<=4250&&c.source<=VOLTAGE&&c.reserved==0;}
inline bool same(const Calibration&a,const Calibration&b){return a.tag==b.tag&&a.offset==b.offset&&a.full==b.full&&a.source==b.source&&a.reserved==b.reserved;}
struct Raw {
 bool valid=false, present=false, usb=false;
 uint8_t charge=7;
 int16_t mv=-1, gauge=-1;
 uint32_t at=0;
};
inline int voltage14(uint8_t hi,uint8_t lo){return ((hi&0x3f)<<8)|lo;}
inline Raw decode(uint8_t s0,uint8_t s1,uint32_t at){
 Raw r;r.valid=true;r.present=(s0&0x08)!=0;r.usb=(s0&0x20)!=0;r.charge=s1&7;r.at=at;return r;
}
inline bool fresh(const Raw&r,uint32_t now){return r.valid&&uint32_t(now-r.at)<=60000;}
inline int measuredMv(const Raw&r){return r.present&&r.mv>=2500&&r.mv<=4500?r.mv:-1;}
inline int correctedMv(const Raw&r,const Calibration&c){int mv=measuredMv(r);return mv<0?-1:mv+c.offset;}
inline int voltagePercent(int mv,int full){
 if(mv<0||full<4050||full>4250)return -1;
 if(mv<=3400)return 0;if(mv>=full)return 100;
 // Approximate voltage curve for a conventional 1S Li-ion cell; not a fuel gauge.
 const int v=3400+(mv-3400)*800/(full-3400);
 constexpr int volts[]={3400,3600,3700,3800,3900,4000,4200};
 constexpr int pct[]={0,10,25,50,70,85,100};
 for(unsigned i=1;i<7;i++)if(v<=volts[i])return pct[i-1]+(v-volts[i-1])*(pct[i]-pct[i-1])/(volts[i]-volts[i-1]);
 return 100;
}
inline int displayedPercent(const Raw&r,const Calibration&c,uint32_t now){
 if(!fresh(r,now)||!r.present)return -1;
 if(c.source==VOLTAGE)return voltagePercent(correctedMv(r,c),c.full);
 return r.gauge>=0&&r.gauge<=100?r.gauge:-1;
}
inline bool referenceOffset(const Raw&r,uint32_t now,int reference,int16_t& out){
 int mv=measuredMv(r);if(!fresh(r,now)||mv<0||reference<2500||reference>4500||reference-mv<-200||reference-mv>200)return false;
 out=int16_t(reference-mv);return true;
}
inline bool fullReference(const Raw&r,const Calibration&c,uint32_t now,uint16_t& out){
 int mv=correctedMv(r,c);if(!fresh(r,now)||!r.present||!r.usb||r.charge!=4||mv<4050||mv>4250)return false;
 out=uint16_t(mv);return true;
}
inline unsigned wifiBars(int rssi){return rssi>=-55?4:rssi>=-67?3:rssi>=-75?2:rssi>=-85?1:0;}
}
