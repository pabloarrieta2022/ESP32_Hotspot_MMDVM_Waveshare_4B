#include "src/display/w4b_power.h"
#if defined(BOARD_WAVESHARE_4B)
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <atomic>
#include "src/display/waveshare_display.h"
#include "src/system/w4b_ota.h"
namespace W4BPower {
namespace {
constexpr uint8_t PMU=0x34, CHIP_ID=0x4a;
portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
Raw raw;
Calibration cal;
std::atomic_flag saving=ATOMIC_FLAG_INIT;
bool read(uint8_t reg,uint8_t* data,size_t n){
 Wire.beginTransmission(PMU);Wire.write(reg);
 if(Wire.endTransmission(false)!=0)return false;
 if(Wire.requestFrom(PMU,n)!=n)return false;
 for(size_t i=0;i<n;i++)data[i]=Wire.read();
 return true;
}
bool enableBatteryAdc(uint8_t adc){
 // Only the measurement-enable bit. Never touch supplies, charger or gauge profile.
 if(adc&1)return true;
 Wire.beginTransmission(PMU);Wire.write(uint8_t(0x30));Wire.write(uint8_t(adc|1));
 return Wire.endTransmission()==0;
}
}
void begin(){
 Calibration c;Preferences p;
 if(p.begin("mmdvm",true)){Calibration stored;if(p.getBytesLength("w4b_power")==sizeof(stored)&&p.getBytes("w4b_power",&stored,sizeof(stored))==sizeof(stored)&&valid(stored))c=stored;p.end();}
 portENTER_CRITICAL(&mux);cal=c;portEXIT_CRITICAL(&mux);
}
void poll(){
 Raw next;uint8_t id=0,st[2]={};
 if(read(0x03,&id,1)&&id==CHIP_ID&&read(0x00,st,2)){
  next=decode(st[0],st[1],millis());
  if(next.present){
   uint8_t percent=0,adc=0,v[2]={};
   if(read(0xa4,&percent,1)&&percent<=100)next.gauge=percent;
   if(read(0x30,&adc,1)){
    if(adc&1){if(read(0x34,v,2)){int mv=voltage14(v[0],v[1]);if(mv>=2500&&mv<=4500)next.mv=mv;}}
    else enableBatteryAdc(adc); // wait until next scheduled sample after enabling
   }
  }
 }
 portENTER_CRITICAL(&mux);raw=next;portEXIT_CRITICAL(&mux);
}
Status status(){
 Raw r;Calibration c;portENTER_CRITICAL(&mux);r=raw;c=cal;portEXIT_CRITICAL(&mux);
 uint32_t now=millis();bool ok=fresh(r,now);
 return {r,c,ok,ok?correctedMv(r,c):-1,displayedPercent(r,c,now)};
}
bool save(const Calibration& c){
 if(!valid(c)||!waveshareDisplayReady()||!waveshareCanRestart()||saving.test_and_set())return false;
 auto old=status().cal;bool ok=same(old,c);
 if(!ok&&waveshareCanRestart()){
  Preferences p;if(p.begin("mmdvm",false)){ok=p.putBytes("w4b_power",&c,sizeof(c))==sizeof(c);p.end();}
  if(ok){portENTER_CRITICAL(&mux);cal=c;portEXIT_CRITICAL(&mux);requestWaveshareLcdRepair();}
 }
 saving.clear();return ok;
}
}
#endif
