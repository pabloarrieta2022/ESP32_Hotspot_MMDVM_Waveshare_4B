#pragma once
#include <stdint.h>
namespace W4BUI {
enum Module:uint8_t {GLOBE,CLOCK,WEATHER,SOUND,IMU,SOLAR,BOOT,COUNT_MODULES};
enum Foreground:uint8_t {VIEW_WORLD,VIEW_CLOCK,VIEW_MENU,VIEW_OTA};
constexpr uint8_t IDLE_COUNT=8,DEFAULT_IDLE=3;
constexpr uint16_t idleSeconds[IDLE_COUNT]={60,120,300,600,900,1800,3600,7200};
struct Settings {
 bool globe=true,sound=false,satellite=true,solar=true,imu=false,idle=true,weather=true,boot=true,voice=false;
 bool invertX=false,invertY=false; bool region=false,chime=true,screenOff=false,key3=false,weatherPush=false,telemetry=false; uint8_t rotation=0; uint8_t city=0,volume=50,delayIndex=DEFAULT_IDLE;
};
inline bool enabled(Module m,Settings s){
 switch(m){case GLOBE:return s.globe;case CLOCK:return s.idle;case WEATHER:return s.weather;case SOUND:return s.sound;case IMU:return s.imu;case SOLAR:return s.solar;case BOOT:return s.boot;default:return false;}
}
inline bool anyEnabled(Settings s){for(unsigned i=0;i<COUNT_MODULES;i++)if(enabled(Module(i),s))return true;return false;}
inline void allOff(Settings&s){s.globe=s.idle=s.weather=s.sound=s.imu=s.solar=s.boot=false;s.telemetry=false;s.key3=false;}
inline void applyModule(Settings&s,Module m,bool en){
 switch(m){
  case GLOBE:s.globe=en;if(!en)s.solar=s.imu=false;break;
  case CLOCK:s.idle=en;if(!en)s.weather=false;break;
  case WEATHER:s.weather=en;if(en)s.idle=true;break;
  case SOUND:s.sound=en;break;
  case IMU:s.imu=en;if(en)s.globe=true;break;
  case SOLAR:s.solar=en;if(en)s.globe=true;break;
  case BOOT:s.boot=en;break;
  default:break;
 }
}
// Optional UI effects are mutually scoped to their foreground. Radio/network stay outside this policy.
inline bool wants(Module m,Settings s,Foreground f){
 if(!enabled(m,s)||f==VIEW_OTA)return false;
 switch(m){case GLOBE:return f==VIEW_WORLD;case SOLAR:case IMU:return f==VIEW_WORLD&&s.globe;
 case CLOCK:return f==VIEW_CLOCK;case WEATHER:return s.idle;
 case SOUND:return f!=VIEW_CLOCK;default:return false;}
}
inline bool idleDue(Settings s,Foreground f,bool radioBusy,uint32_t elapsedMs){
 return s.idle&&f==VIEW_WORLD&&!radioBusy&&elapsedMs>=uint32_t(idleSeconds[s.delayIndex<IDLE_COUNT?s.delayIndex:DEFAULT_IDLE])*1000u;
}
}
