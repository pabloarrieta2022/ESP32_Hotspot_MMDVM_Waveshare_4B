#include "src/display/w4b_desktop.h"
#include "src/display/w4b_ui_settings.h"
#include "src/system/system_logger.h"
#include "src/system/w4b_ota.h"
#include <nvs.h>
#include <esp_heap_caps.h>
#include <atomic>
#include <freertos/semphr.h>
#include <time.h>
#include <cstring>
#include "src/system/system_worldmap.h"
#include <esp_system.h>
namespace W4BUI {
const char*const actionNames[ACT_COUNT]={"Nada","Siguiente","Mundo","Radio","Actividad","Reloj","Silencio","Luz","Atlas Solar","Centrar"};
const char*const traceNames[TR_COUNT]={"Radio","Red","Interfaz","Clima","Audio","RTC","Recursos"};
const char*const levelNames[6]={"OFF","ERROR","WARN","INFO","DEBUG","TRACE"};
const char*const globeStyleNames[STYLE_COUNT]={"ORBITAL","ATLAS","RADAR","NOCTURNO","MINIMAL","NEON","ATLAS SOLAR"};
const char*const globeMotionNames[MOTION_COUNT]={"ESTATICO","INTELIGENTE","CONTINUO"};
static GeoOptions geo;static std::atomic<bool> recoveryHold{false};
static DesktopOptions opts;static portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
static SemaphoreHandle_t writer=nullptr;
static Notice* ring=nullptr;static uint8_t head=0,count=0;
static std::atomic<uint32_t> pauses{0},stamp{0};
static std::atomic<uint32_t> restartAt[COUNT_MODULES];
DesktopOptions desktop(){portENTER_CRITICAL(&mux);auto o=opts;portEXIT_CRITICAL(&mux);return o;}
static DesktopOptions clean(DesktopOptions o){
 o.flags&=0x1fffu;
 for(auto &k:o.keys)if(k>=ACT_COUNT)k=ACT_NONE;
 for(auto &l:o.levels)if(l>TL_TRACE)l=TL_OFF;
 if(o.frame>2)o.frame=1;if(o.clock>4)o.clock=0;if(o.palette>2)o.palette=0;
 if(o.weatherPeriod>3)o.weatherPeriod=1;if(o.nightStart>23)o.nightStart=22;if(o.nightEnd>23)o.nightEnd=7;
 if(!(o.flags&DEVELOPER))for(auto& l:o.levels)l=TL_OFF;
 return o;
}
GeoOptions geoOptions(){portENTER_CRITICAL(&mux);auto o=geo;portEXIT_CRITICAL(&mux);return o;}
static GeoOptions cleanGeo(GeoOptions o){
 o.home[2]=0;float lat,lon;const char* iso=nullptr;if(!findCountryLatLon(String(o.home),lat,lon,&iso)||!iso)strcpy(o.home,"AR");else strlcpy(o.home,iso,3);
 o.style=STYLE_SOLAR;o.autoTheme=false;if(o.motion>=MOTION_COUNT)o.motion=MOTION_SMART;
 if(o.returnIndex>=6)o.returnIndex=2;if(o.transition>2)o.transition=1;if(o.lcdMHz<6||o.lcdMHz>8)o.lcdMHz=6;return o;
}
bool saveGeoOptions(GeoOptions o){
 if(!writer||W4BOta::state()!=W4BOta::Idle||!xSemaphoreTake(writer,pdMS_TO_TICKS(200)))return false;
 o=cleanGeo(o);nvs_handle_t h;bool ok=false;
 if(nvs_open("mmdvm",NVS_READWRITE,&h)==ESP_OK){ok=nvs_set_blob(h,"w4b_geo81",&o,sizeof(o))==ESP_OK&&nvs_commit(h)==ESP_OK;nvs_close(h);}
 if(ok){portENTER_CRITICAL(&mux);geo=o;portEXIT_CRITICAL(&mux);++stamp;}
 xSemaphoreGive(writer);return ok;
}
bool confirmLcdPreference(uint8_t mhz){auto o=geoOptions();o.lcdMHz=mhz;return saveGeoOptions(o);}
bool globeRecoveryHeld(){return recoveryHold.load();}
void resumeGlobeRecovery(){recoveryHold.store(false);pauses.fetch_and(~(1u<<GLOBE));restartAt[GLOBE].store(0);++stamp;}
void beginDesktop(){
 writer=xSemaphoreCreateMutex();DesktopOptions o; nvs_handle_t h;
 if(nvs_open("mmdvm",NVS_READONLY,&h)==ESP_OK){size_t n=sizeof(o);DesktopOptions stored;if(nvs_get_blob(h,"w4b_desk70",&stored,&n)==ESP_OK&&n==sizeof(stored))o=stored;nvs_close(h);}
 o=clean(o);
 GeoOptions g;if(nvs_open("mmdvm",NVS_READONLY,&h)==ESP_OK){size_t n=sizeof(g);GeoOptions stored;if(nvs_get_blob(h,"w4b_geo81",&stored,&n)==ESP_OK&&n==sizeof(stored))g=stored;else{uint32_t old;if(nvs_get_u32(h,"w4b_mod60",&old)==ESP_OK)g.style=(old&2)?STYLE_ORBITAL:STYLE_ATLAS;}nvs_close(h);}
 auto reason=esp_reset_reason();bool abnormal=reason==ESP_RST_PANIC||reason==ESP_RST_INT_WDT||reason==ESP_RST_TASK_WDT||reason==ESP_RST_WDT||reason==ESP_RST_BROWNOUT;
 if(abnormal)recoveryHold.store(true);
 g=cleanGeo(g);portENTER_CRITICAL(&mux);opts=o;geo=g;portEXIT_CRITICAL(&mux);
 // Only a fixed 1 KiB PSRAM notice ring, no task or permanent queue in internal RAM.
 ring=(Notice*)heap_caps_calloc(12,sizeof(Notice),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
}
bool saveDesktop(DesktopOptions o){
 if(!writer||W4BOta::state()!=W4BOta::Idle||!xSemaphoreTake(writer,pdMS_TO_TICKS(150)))return false;
 o=clean(o);bool ok=false;nvs_handle_t h;
 if(nvs_open("mmdvm",NVS_READWRITE,&h)==ESP_OK){ok=nvs_set_blob(h,"w4b_desk70",&o,sizeof(o))==ESP_OK&&nvs_commit(h)==ESP_OK;nvs_close(h);}
 if(ok){portENTER_CRITICAL(&mux);opts=o;portEXIT_CRITICAL(&mux);if(!(o.flags&DEVELOPER)){pauses.store(0);for(auto& t:restartAt)t.store(0);}++stamp;}
 xSemaphoreGive(writer);return ok;
}
bool flag(DFlag f){return desktop().flags&uint32_t(f);}
bool nightNow(){auto o=desktop();if(!(o.flags&NIGHT))return false;time_t t=time(nullptr);tm tmv{};if(t<1700000000||!localtime_r(&t,&tmv))return false;return o.nightStart==o.nightEnd?false:o.nightStart<o.nightEnd?tmv.tm_hour>=o.nightStart&&tmv.tm_hour<o.nightEnd:tmv.tm_hour>=o.nightStart||tmv.tm_hour<o.nightEnd;}
void trace(TraceSource s,TraceLevel l,const char* message){
 if(s>=TR_COUNT||l==TL_OFF||l>TL_TRACE)return;auto o=desktop();if(!(o.flags&DEVELOPER)||l>o.levels[s])return;
 char line[136];snprintf(line,sizeof(line),"[W4B %s/%s] %.95s",traceNames[s],levelNames[l],message);
 addLogMessage(String(line));
}
void event(TraceSource s,TraceLevel l,const char* message){
 if(s>=TR_COUNT)return;
 if(ring){Notice n{};n.ms=millis();n.source=s;n.level=l;strlcpy(n.text,message,sizeof(n.text));portENTER_CRITICAL(&mux);ring[head]=n;head=(head+1)%12;if(count<12)count++;portEXIT_CRITICAL(&mux);}
 trace(s,l,message);++stamp;
}
int notices(Notice* out,int max){
 if(!out||max<=0||!ring)return 0;portENTER_CRITICAL(&mux);int n=min(int(count),max);for(int i=0;i<n;i++)out[i]=ring[(head+11-i)%12];portEXIT_CRITICAL(&mux);return n;
}
void pollSupervisor(bool network,bool link,bool radio){
 static uint8_t last=255;uint8_t v=(network?1:0)|(link?2:0)|(radio?4:0);if(v==last)return;
 if(last==255||((v^last)&1))event(TR_NET,network?TL_INFO:TL_WARN,network?"Wi-Fi conectado":"Wi-Fi sin enlace");
 if(last==255||((v^last)&2))event(TR_NET,link?TL_INFO:TL_WARN,link?"Red digital conectada":"Red digital sin enlace");
 if((last!=255)&&((v^last)&4))trace(TR_RADIO,TL_DEBUG,radio?"Radio activa":"Radio libre");
 last=v;
}
bool setRuntimePause(Module m,bool paused){
 if(m>=COUNT_MODULES||!flag(DEVELOPER)||W4BOta::state()!=W4BOta::Idle)return false;
 restartAt[m].store(0);if(paused)pauses.fetch_or(1u<<m);else pauses.fetch_and(~(1u<<m));++stamp;event(TR_RES,TL_INFO,paused?"Pausa de modulo solicitada":"Modulo reanudado");return true;
}
bool runtimePaused(Module m){if(m>=COUNT_MODULES)return false;uint32_t deadline=restartAt[m].load();if(deadline&&(int32_t)(millis()-deadline)>=0){restartAt[m].store(0);pauses.fetch_and(~(1u<<m));++stamp;}return (pauses.load()&(1u<<m))!=0;}
bool restartModule(Module m){if(m==BOOT||!setRuntimePause(m,true))return false;restartAt[m].store(millis()+(m==WEATHER?6500:2500));return true;}
uint32_t runtimeStamp(){return stamp.load();}
void disableDeveloper(){auto o=desktop();o.flags&=~DEVELOPER;saveDesktop(o);}
uint32_t frameInterval(bool radio){
 auto o=desktop();size_t ram=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
 if(geoOptions().adaptive&&ram<16000)return radio?1400:850;
 return radio?(o.frame==2?650:o.frame==1?850:1200):(o.frame==2?250:o.frame==1?400:650);
}
}
