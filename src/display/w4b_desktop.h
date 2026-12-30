#pragma once
#include <Arduino.h>
#include "src/display/w4b_module_policy.h"
#include "src/display/w4b_geo_policy.h"
namespace W4BUI {
enum Action:uint8_t {ACT_NONE,ACT_NEXT,ACT_WORLD,ACT_RADIO,ACT_ACTIVITY,ACT_CLOCK,ACT_MUTE,ACT_LIGHT,ACT_THEME,ACT_FOCUS,ACT_COUNT};
enum DFlag:uint32_t {AUTO_WORLD=1u,RETURN_PAGE=2u,TOUCH_TONE=4u,NET_TONE=8u,RF_TONE=16u,END_TONE=32u,LINK_TONE=64u,FAV_TONE=128u,NIGHT=256u,DEVELOPER=512u,GESTURES=1024u,HISTORY_MAP=2048u,HIDE_FLAGS=4096u};
enum GlobeStyle:uint8_t {STYLE_ORBITAL,STYLE_ATLAS,STYLE_RADAR,STYLE_NIGHT,STYLE_MINIMAL,STYLE_NEON,STYLE_SOLAR,STYLE_COUNT};
extern const char*const globeStyleNames[STYLE_COUNT];
extern const char*const globeMotionNames[MOTION_COUNT];
constexpr uint16_t RETURN_SECONDS[]={5,15,30,60,120,300};
struct GeoOptions {
 char home[3]={'A','R',0};uint8_t style=STYLE_SOLAR,motion=MOTION_SMART,returnIndex=2,transition=1,lcdMHz=6;
 bool autoTheme=false,protocolColor=true,adaptive=true,showCount=true;
};
GeoOptions geoOptions();
bool saveGeoOptions(GeoOptions o);
bool confirmLcdPreference(uint8_t mhz);
bool globeRecoveryHeld();
void resumeGlobeRecovery();
enum TraceSource:uint8_t {TR_RADIO,TR_NET,TR_UI,TR_WEATHER,TR_AUDIO,TR_RTC,TR_RES,TR_COUNT};
enum TraceLevel:uint8_t {TL_OFF,TL_ERROR,TL_WARN,TL_INFO,TL_DEBUG,TL_TRACE};
struct DesktopOptions {
 uint32_t flags=AUTO_WORLD|TOUCH_TONE|NET_TONE|END_TONE|FAV_TONE|GESTURES;
 uint8_t keys[6]={ACT_NEXT,ACT_WORLD,ACT_LIGHT,ACT_MUTE,ACT_ACTIVITY,ACT_LIGHT};
 uint8_t frame=1,clock=0,palette=0,weatherPeriod=1,nightStart=22,nightEnd=7;
 uint8_t levels[TR_COUNT]={0,0,0,0,0,0,0};
};
constexpr uint8_t WEATHER_PERIODS[]={5,15,30,60};
extern const char*const actionNames[ACT_COUNT];
extern const char*const traceNames[TR_COUNT];
extern const char*const levelNames[6];
DesktopOptions desktop();
void beginDesktop();
bool saveDesktop(DesktopOptions o);
bool flag(DFlag f);
bool nightNow();
void trace(TraceSource s,TraceLevel l,const char* message);
void event(TraceSource s,TraceLevel l,const char* message);
struct Notice {uint32_t ms;uint8_t source,level;char text[62];};
int notices(Notice* out,int max);
void pollSupervisor(bool network,bool link,bool radio);
bool setRuntimePause(Module m,bool paused);
bool runtimePaused(Module m);
bool restartModule(Module m);
uint32_t runtimeStamp();
void disableDeveloper();
uint32_t frameInterval(bool radio);
}
