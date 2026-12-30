#pragma once
#include <stdint.h>
// Display-only ownership. App code and assets are XIP flash; mutable contexts are lazy PSRAM.
// No screen policy stops the radio core, network connection, messages or enabled audio monitor.
namespace W4BScreen {
enum Resource:uint8_t { ATLAS=1,HISTORY=2,SCAN=4,ADMIN=8,TERMINAL=16 };
enum View:uint8_t { BASIC,WORLD,CLOCK,STATUS,WIFI_SCAN,ADMIN_EDIT,LOCAL_RADIO,UPDATE };
constexpr uint8_t requested(View v,bool orbital=false,bool visible=true){
 if(!visible)return 0;
 switch(v){case WORLD:return ATLAS;case CLOCK:return orbital?ATLAS:0;case STATUS:return HISTORY;
 case WIFI_SCAN:return SCAN;case ADMIN_EDIT:return ADMIN;case LOCAL_RADIO:return TERMINAL;default:return 0;}
}
constexpr uint8_t release(uint8_t oldMask,uint8_t newMask){return oldMask&~newMask;}
constexpr bool needQueues(bool focus,bool monitor,bool hardware,bool ptt,bool tail,bool air,bool test){
 return focus||monitor||hardware||ptt||tail||air||test;
}
struct Status {uint32_t transitions;uint8_t requested,active;};
}
