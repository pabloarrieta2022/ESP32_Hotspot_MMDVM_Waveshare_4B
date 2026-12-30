#include <cassert>
#include <cstdio>
#include <Wire.h>
#include <Arduino.h>
#include "src/display/w4b_power.h"
using namespace W4BPower;
MockWire Wire; uint32_t mockMillis=100;std::vector<uint8_t> prefBytes;unsigned prefWrites=0,repairs=0;bool ready=true,idle=true;
bool waveshareDisplayReady(){return ready;} bool waveshareCanRestart(){return idle;}void requestWaveshareLcdRepair(){++repairs;}
int main(){begin();assert(!status().fresh);Wire.reg[3]=0x4a;Wire.reg[0]=0x20;poll();auto s=status();assert(s.fresh&&s.raw.usb&&!s.raw.present&&s.percent==-1&&Wire.writes.empty());
 Wire.reg[0]=0x28;Wire.reg[1]=4;Wire.reg[0xa4]=77;Wire.reg[0x30]=0x90;Wire.reg[0x34]=0x0f;Wire.reg[0x35]=0xa0;poll();s=status();assert(s.raw.present&&s.percent==77&&s.mv==-1);assert(Wire.writes.size()==1&&Wire.writes[0]==0x30&&Wire.reg[0x30]==0x91);
 mockMillis+=10000;poll();s=status();assert(s.mv==4000&&s.percent==77&&Wire.writes.size()==1);Wire.reg[0]=0x08;poll();assert(!status().raw.usb);
 auto c=s.cal;c.offset=50;idle=false;assert(!save(c)&&prefWrites==0);idle=true;ready=false;assert(!save(c));ready=true;assert(save(c)&&prefWrites==1&&repairs==1&&status().mv==4050);assert(save(c)&&prefWrites==1);begin();assert(same(status().cal,c));
 mockMillis+=60001;assert(!status().fresh&&status().percent==-1);Wire.reg[3]=0;poll();assert(!status().fresh);Wire.reg[3]=0x4a;Wire.fail=true;poll();assert(!status().fresh&&Wire.writes.size()==1);puts("PASS: real AXP2101 driver via I2C mock, ADC-only write, USB/battery presence, NVS guard/persistence and stale/error path");}
