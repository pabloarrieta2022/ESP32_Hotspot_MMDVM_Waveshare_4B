#include "src/system/w4b_health.h"
#include "src/display/w4b_touch_admin.h"
#pragma once
#include "src/display/w4b_desktop.h"
#include "src/display/w4b_local_hw.h"
#include "src/display/w4b_power.h"
#include "src/display/w4b_weather.h"
#include "src/system/system_ntp.h"
#include "src/system/w4b_live_stats.h"
#include "src/system/system_modem.h"
#include "src/system/system_activity.h"
#include "src/display/w4b_terminal.h"
#include "src/mmdvm/mmdvm_dmr.h"
#include "src/mmdvm/mmdvm_ysf.h"
#include "src/mmdvm/mmdvm_m17.h"
#include "src/mmdvm/mmdvm_dstar.h"
#include "src/mmdvm/mmdvm_nxdn.h"
#include "src/mmdvm/mmdvm_p25.h"
#include "src/mmdvm/mmdvm_ysf2dmr.h"
#include "src/mmdvm/mmdvm_nxdn2dmr.h"
#include <WiFi.h>
#include "src/web/include/html_out.h"
extern int requestCount;
String getW4BDesktopPageHTML();
String getW4BMessagesPageHTML();
String getW4BLivePageHTML();
String getW4BPowerPageHTML();
extern String userCallsign;extern uint32_t dmrRxFreq,dmrTxFreq;extern volatile bool dmrLoggedIn;extern bool softAPActive;
#include "src/services/w4b_messages.h"
#include "src/system/system_webserver.h"
#include "src/system/w4b_ota.h"
#include "src/display/w4b_ui_settings.h"
#include "src/display/waveshare_display.h"
#include "src/mmdvm/mmdvm_mode.h"
#include <ArduinoJson.h>
#include "src/system/system_worldmap.h"
#include <esp_heap_caps.h>
#include <esp_system.h>
namespace {
class W4BJsonAllocator : public ArduinoJson::Allocator {
public:
 void* allocate(size_t n)override{return heap_caps_malloc(n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);}
 void deallocate(void* p)override{free(p);}
 void* reallocate(void* p,size_t n)override{return heap_caps_realloc(p,n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);}
};
bool desktopAuth(){if(w4bFirmwareAuthorized(server))return true;server.send(401,"text/plain","Inicie sesion como administrador");return false;}
void sendDesktopJson(JsonDocument& d){
 size_t size=measureJson(d);if(d.overflowed()||size>8192){server.send(503,"text/plain","Memoria insuficiente");return;}char* b=(char*)heap_caps_malloc(size+1,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(!b){server.send(503,"text/plain","PSRAM insuficiente");return;}
 serializeJson(d,b,size+1);server.sendHeader("Cache-Control","no-store");server.setContentLength(size);server.send(200,"application/json","");server.sendContent(b,size);free(b);
}
bool uintField(JsonObjectConst in,const char* k,uint32_t max,uint32_t &out){JsonVariantConst v=in[k];if(!v.is<uint32_t>()||v.as<uint32_t>()>max)return false;out=v.as<uint32_t>();return true;}
void desktopStatus(){
 using namespace W4BUI;if(!desktopAuth())return;if(!resources(6500,1500,16384)){server.send(503,"text/plain","RAM baja, reintente");return;}
 W4BJsonAllocator alloc;JsonDocument d(&alloc);auto v=desktop();auto s=settings();auto w=weather();
 d["version"]="1.0.0";d["lcdLanguage"]=W4BAdmin::language();d["activeMode"]=mmdvmModeName(mmdvmActiveMode);d["rfMode"]=mmdvmModeName(mmdvmModemMode(mmdvmActiveMode));d["crossPsram"]=mmdvmCrossBufferBytes();d["reset"]=(int)esp_reset_reason();d["ram"]=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);d["block"]=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);d["minimum"]=heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);d["psram"]=ESP.getFreePsram();d["rtc"]=localRtcValid();d["ntp"]=confirmedNtp();d["audio"]=audioStatus();d["weather"]=weatherStatus();d["developer"]=flag(DEVELOPER);d["sound"]=s.sound;d["chime"]=s.chime;d["key3"]=s.key3;d["voice"]=s.voice;d["volume"]=s.volume;d["weatherPush"]=s.weatherPush;d["city"]=s.city;d["delayIndex"]=s.delayIndex;d["rotation"]=s.rotation;d["invertX"]=s.invertX;d["invertY"]=s.invertY;d["screenOff"]=s.screenOff;d["telemetry"]=s.telemetry;auto citiesJson=d["cities"].to<JsonArray>();for(unsigned i=0;i<cityCount;i++)citiesJson.add(cities[i].name);char relay[32];weatherRelay(relay,sizeof(relay));d["weatherRelay"]=relay;
 JsonObject c=d["config"].to<JsonObject>();c["flags"]=v.flags;c["palette"]=v.palette;c["frame"]=v.frame;c["clock"]=v.clock;c["weatherPeriod"]=v.weatherPeriod;c["nightStart"]=v.nightStart;c["nightEnd"]=v.nightEnd;auto keys=c["keys"].to<JsonArray>();for(auto k:v.keys)keys.add(k);auto levels=c["levels"].to<JsonArray>();auto names=d["traceNames"].to<JsonArray>();for(int i=0;i<TR_COUNT;i++){levels.add(v.levels[i]);names.add(traceNames[i]);}
 auto m=d["modules"].to<JsonArray>();for(unsigned i=0;i<COUNT_MODULES;i++){auto o=m.add<JsonObject>();o["name"]=moduleNames[i];o["state"]=stateName(state(Module(i)));o["enabled"]=enabled(Module(i),s);o["paused"]=runtimePaused(Module(i));}
 auto weatherData=d["weatherData"].to<JsonObject>();weatherData["valid"]=w.valid;weatherData["city"]=w.city;weatherData["temp"]=w.temp;weatherData["apparent"]=w.apparent;weatherData["humidity"]=w.humidity;weatherData["wind"]=w.wind;weatherData["code"]=w.code;weatherData["epoch"]=w.epoch;
 weatherData["cache"]=w.fromFlash;auto age=weatherAgeMinutes(w);if(w.valid&&age!=UINT32_MAX)weatherData["ageMinutes"]=age;
 auto q=weatherDiagnostic();auto wd=d["wxDiag"].to<JsonObject>();wd["http"]=q.http;wd["tls"]=q.tls;wd["bytes"]=q.bytes;wd["ram"]=q.ram;wd["block"]=q.block;wd["psram"]=q.psram;
 auto g=geoOptions();auto geo=d["geo"].to<JsonObject>();geo["style"]=g.style;geo["motion"]=g.motion;geo["home"]=g.home;geo["returnIndex"]=g.returnIndex;geo["transition"]=g.transition;geo["autoTheme"]=g.autoTheme;geo["protocolColor"]=g.protocolColor;geo["adaptive"]=g.adaptive;geo["showCount"]=g.showCount;geo["lcdMHz"]=g.lcdMHz;geo["region"]=s.region;geo["recoveryHold"]=globeRecoveryHeld();
 auto lcd=d["lcd"].to<JsonObject>();lcd["measured"]=waveshareLcdMeasuredKHz();lcd["mhz"]=waveshareLcdClockMHz();lcd["trial"]=waveshareLcdTrialSeconds();lcd["bounce"]=waveshareLcdBounceLines();lcd["repairs"]=waveshareLcdRepairs();lcd["status"]=waveshareLcdStatus();
 auto n=d["notices"].to<JsonArray>();Notice ns[12];int count=notices(ns,12);for(int i=0;i<count;i++){auto o=n.add<JsonObject>();o["source"]=traceNames[ns[i].source];o["text"]=ns[i].text;o["ms"]=ns[i].ms;o["level"]=ns[i].level;}
 sendDesktopJson(d);
}
void desktopPost(){
 using namespace W4BUI;if(!desktopAuth())return;if(W4BOta::state()!=W4BOta::Idle){server.send(409,"text/plain","OTA activa");return;}
 String body=server.arg("plain");if(body.length()>1300||!body.length()){server.send(400,"text/plain","JSON invalido");return;}W4BJsonAllocator alloc;JsonDocument d(&alloc);if(deserializeJson(d,body)){server.send(400,"text/plain","JSON invalido");return;}const char* action=d["action"]|"";
 bool ok=false;
 if(!strcmp(action,"language")){uint32_t v;if(!uintField(d.as<JsonObjectConst>(),"language",2,v)||W4BUI::radioBusy()){server.send(409,"text/plain","Idioma invalido / radio activa");return;}ok=W4BAdmin::setLanguage(v);}
 else if(!strcmp(action,"save")){
  auto o=desktop();auto s=settings();JsonObjectConst c=d["config"].as<JsonObjectConst>(),l=d["legacy"].as<JsonObjectConst>();uint32_t x=0;
  if(!uintField(c,"flags",0x1fff,x)){server.send(400,"text/plain","Flags invalidos");return;}o.flags=x;
  const char* k[]={"palette","frame","clock","weatherPeriod","nightStart","nightEnd"};uint8_t* fields[]={&o.palette,&o.frame,&o.clock,&o.weatherPeriod,&o.nightStart,&o.nightEnd};uint8_t max[]={2,2,4,3,23,23};for(int i=0;i<6;i++){if(!uintField(c,k[i],max[i],x)){server.send(400,"text/plain","Campo invalido");return;}*fields[i]=x;}
  JsonArrayConst keys=c["keys"].as<JsonArrayConst>(),levels=c["levels"].as<JsonArrayConst>();if(keys.size()!=6||levels.size()!=TR_COUNT){server.send(400,"text/plain","Pulsadores o niveles invalidos");return;}
  for(int i=0;i<6;i++){if(!keys[i].is<uint8_t>()||keys[i].as<uint8_t>()>=ACT_COUNT){server.send(400,"text/plain","Accion invalida");return;}o.keys[i]=keys[i];}
  for(int i=0;i<TR_COUNT;i++){if(!levels[i].is<uint8_t>()||levels[i].as<uint8_t>()>TL_TRACE){server.send(400,"text/plain","Nivel invalido");return;}o.levels[i]=levels[i];}
  const char* bkeys[]={"sound","chime","key3","voice","weatherPush","invertX","invertY","screenOff","telemetry"};for(auto k:bkeys)if(!l[k].is<bool>()){server.send(400,"text/plain","Booleano invalido");return;}
  if(!uintField(l,"volume",100,x)){server.send(400,"text/plain","Volumen invalido");return;}s.sound=l["sound"];s.chime=l["chime"];s.key3=l["key3"];s.voice=l["voice"];s.weatherPush=l["weatherPush"];s.volume=x;s.invertX=l["invertX"];s.invertY=l["invertY"];s.screenOff=l["screenOff"];s.telemetry=l["telemetry"];if(!uintField(l,"city",cityCount-1,x)){server.send(400,"text/plain","Ciudad invalida");return;}s.city=x;if(!uintField(l,"delayIndex",IDLE_COUNT-1,x)){server.send(400,"text/plain","Tiempo de reposo invalido");return;}s.delayIndex=x;if(!uintField(l,"rotation",3,x)){server.send(400,"text/plain","Orientacion invalida");return;}s.rotation=x;
  ok=saveDesktop(o)&&save(s);if(ok)requestWeatherRefresh();
 }else if(!strcmp(action,"geo-save")){
  auto g=geoOptions();auto s=settings();JsonObjectConst c=d["geo"].as<JsonObjectConst>();uint32_t x;const char* k[]={"style","motion","returnIndex","transition"};uint8_t* fields[]={&g.style,&g.motion,&g.returnIndex,&g.transition};uint8_t max[]={STYLE_COUNT-1,MOTION_COUNT-1,5,2};for(int i=0;i<4;i++){if(!uintField(c,k[i],max[i],x)){server.send(400,"text/plain","Opcion geografica invalida");return;}*fields[i]=x;}
  const char* home=c["home"]|"";float a,b;if(strlen(home)!=2||!findCountryLatLon(String(home),a,b)){server.send(400,"text/plain","Pais sin datos");return;}strlcpy(g.home,home,3);
  const char* names[]={"autoTheme","protocolColor","adaptive","showCount","region"};bool* values[]={&g.autoTheme,&g.protocolColor,&g.adaptive,&g.showCount,&s.region};for(int i=0;i<5;i++){if(!c[names[i]].is<bool>()){server.send(400,"text/plain","Booleano geografico invalido");return;}*values[i]=c[names[i]].as<bool>();}ok=saveGeoOptions(g)&&saveOptions(s);
 }else if(!strcmp(action,"enable")){uint32_t m;if(!uintField(d.as<JsonObjectConst>(),"module",COUNT_MODULES-1,m)||!d["enabled"].is<bool>()){server.send(400,"text/plain","Modulo invalido");return;}ok=setModule(Module(m),d["enabled"].as<bool>());
 }else if(!strcmp(action,"resume-globe")){ok=setModule(GLOBE,true);
 }else if(!strcmp(action,"audio-test")){requestAudioTest();ok=true;}
 else if(!strcmp(action,"weather-refresh")){requestWeatherRefresh();ok=true;}
 else if(!strcmp(action,"lcd-repair")){requestWaveshareLcdRepair();ok=true;}
 else if(!strcmp(action,"lcd-clock")){uint32_t mhz;if(!uintField(d.as<JsonObjectConst>(),"mhz",8,mhz)||mhz<6){server.send(400,"text/plain","PCLK fuera de rango");return;}ok=requestWaveshareLcdClock(mhz);}
 else if(!strcmp(action,"lcd-confirm")){ok=confirmWaveshareLcdClock();}
 else if(!strcmp(action,"reboot")){if(!flag(DEVELOPER)||strcmp(d["confirm"]|"","REINICIAR")||!waveshareCanRestart()){server.send(409,"text/plain","Reinicio requiere desarrollo, confirmacion y radio en reposo");return;}server.send(202,"application/json","{\"ok\":true}");delay(250);if(waveshareCanRestart())ESP.restart();return;}
 else if(!strcmp(action,"pause")||!strcmp(action,"resume")||!strcmp(action,"restart")){uint32_t m;if(!uintField(d.as<JsonObjectConst>(),"module",COUNT_MODULES-1,m)){server.send(400,"text/plain","Modulo invalido");return;}ok=!strcmp(action,"restart")?restartModule(Module(m)):setRuntimePause(Module(m),!strcmp(action,"pause"));}
 else{server.send(400,"text/plain","Accion invalida");return;}
 if(!ok){server.send(409,"text/plain","Accion rechazada: revise Desarrollo, radio en reposo, medicion LCD y memoria");return;}server.send(200,"application/json","{\"ok\":true}");
}
void desktopLcdStatus(){if(!desktopAuth())return;char b[240];snprintf(b,sizeof(b),"{\"mhz\":%u,\"measured\":%lu,\"trial\":%lu,\"bounce\":%u,\"repairs\":%lu,\"status\":\"%s\"}",waveshareLcdClockMHz(),(unsigned long)waveshareLcdMeasuredKHz(),(unsigned long)waveshareLcdTrialSeconds(),waveshareLcdBounceLines(),(unsigned long)waveshareLcdRepairs(),waveshareLcdStatus());server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",b);}
void messageStatus(){
 if(!desktopAuth())return;if(!W4BUI::resources(6500,1500,16384)){server.send(503,"text/plain","RAM baja, reintente");return;}
 W4BJsonAllocator alloc;JsonDocument d(&alloc);auto c=W4BMsg::config();auto st=W4BMsg::summary();
 auto cfg=d["config"].to<JsonObject>();cfg["enabled"]=bool(c.enabled);cfg["ip"]=bool(c.ip);cfg["monitor"]=bool(c.monitor);cfg["alert"]=bool(c.alert);cfg["node"]=String(c.node);cfg["group"]=String(c.group);
 d["ready"]=st.ready;d["connected"]=st.connected;d["count"]=st.count;d["pending"]=st.pending;d["stamp"]=st.stamp;d["dropped"]=st.dropped;
 if(server.hasArg("config")){W4BMsg::Broker b{};bool pending=false;if(W4BMsg::brokerConfig(b,pending)){auto j=d["broker"].to<JsonObject>();j["enabled"]=bool(b.enabled);j["host"]=String(b.host);j["port"]=b.port;j["user"]=String(b.user);j["pending"]=pending;}}
 auto arr=d["items"].to<JsonArray>();for(unsigned i=0;i<st.count;i++){W4BMsg::Entry e{};if(!W4BMsg::item(i,e))break;auto row=arr.add<JsonObject>();row["status"]=W4BMsg::statusName(e.status);row["peer"]=String(e.peer);row["text"]=String(e.text);}
 sendDesktopJson(d);
}
void messagePost(){
 if(!desktopAuth())return;if(W4BOta::state()!=W4BOta::Idle){server.send(409,"text/plain","OTA activa");return;}
 String body=server.arg("plain");if(body.length()>900||!body.length()){server.send(400,"text/plain","Peticion invalida");return;}
 W4BJsonAllocator alloc;JsonDocument d(&alloc);if(deserializeJson(d,body)){server.send(400,"text/plain","JSON invalido");return;}
 const char* a=d["action"]|"";bool ok=false;
 if(!strcmp(a,"send"))ok=W4BMsg::send(d["to"]|"",d["text"]|"");
 else if(!strcmp(a,"clear"))ok=W4BMsg::clear();
 else if(!strcmp(a,"save")){auto c=W4BMsg::config();const char* n=d["node"]|"",*g=d["group"]|"";if(!W4BMsg::nameOK(n)||!W4BMsg::nameOK(g)||!d["enabled"].is<bool>()||!d["ip"].is<bool>()||!d["monitor"].is<bool>()||!d["alert"].is<bool>()){server.send(400,"text/plain","Configuracion invalida");return;}strlcpy(c.node,n,sizeof(c.node));strlcpy(c.group,g,sizeof(c.group));c.enabled=d["enabled"].as<bool>();c.ip=d["ip"].as<bool>();c.monitor=d["monitor"].as<bool>();c.alert=d["alert"].as<bool>();ok=W4BMsg::save(c);}
 else if(!strcmp(a,"broker")){W4BMsg::Broker b{};bool pending=false;auto h=d["host"]|"",u=d["user"]|"";if(!W4BMsg::brokerConfig(b,pending)||!d["enabled"].is<bool>()||!d["port"].is<uint16_t>()||strlen(h)>=sizeof(b.host)||strlen(u)>=sizeof(b.user)){server.send(400,"text/plain","Broker invalido");return;}b.enabled=d["enabled"].as<bool>();b.port=d["port"].as<uint16_t>();strlcpy(b.host,h,sizeof(b.host));strlcpy(b.user,u,sizeof(b.user));if(d["password"].is<const char*>()){const char* p=d["password"];if(strlen(p)>=sizeof(b.password)){server.send(400,"text/plain","Clave demasiado larga");return;}strlcpy(b.password,p,sizeof(b.password));}ok=W4BMsg::stageBroker(b);}
 else if(!strcmp(a,"broker-cancel"))ok=W4BMsg::cancelBroker();
 else{server.send(400,"text/plain","Accion invalida");return;}
 if(!ok){server.send(409,"text/plain","Revise datos, memoria, cola, servicio o radio en reposo");return;}server.send(200,"application/json","{\"ok\":true}");
}
#ifdef BOARD_WAVESHARE_4B
void powerJson(){
 auto s=W4BPower::status();bool sta=WiFi.status()==WL_CONNECTED;int rssi=sta?WiFi.RSSI():0;
 char json[380];snprintf(json,sizeof json,R"JSON({"valid":%s,"usb":%s,"present":%s,"charge":%u,"gauge":%d,"percent":%d,"rawMv":%d,"mv":%d,"offset":%d,"full":%u,"source":%u,"sta":%s,"ap":%s,"rssi":%d,"bars":%u,"age":%lu})JSON",
 s.fresh?"true":"false",s.fresh&&s.raw.usb?"true":"false",s.fresh&&s.raw.present?"true":"false",s.fresh?unsigned(s.raw.charge):7u,s.fresh?s.raw.gauge:-1,s.percent,s.fresh?W4BPower::measuredMv(s.raw):-1,s.mv,s.cal.offset,unsigned(s.cal.full),unsigned(s.cal.source),sta?"true":"false",softAPActive?"true":"false",rssi,sta&&rssi<0?W4BPower::wifiBars(rssi):0u,s.fresh?(unsigned long)((millis()-s.raw.at)/1000):0ul);
 server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",json);
}
bool powerInt(const String& value,int lo,int hi,int& out){
 if(!value.length()||value.length()>6)return false;
 size_t i=value[0]=='-'?1:0;if(i==value.length())return false;
 for(;i<value.length();i++)if(value[i]<'0'||value[i]>'9')return false;
 long v=value.toInt();if(v<lo||v>hi)return false;out=int(v);return true;
}
void powerStatus(){if(desktopAuth())powerJson();}
void powerPost(){
 if(!desktopAuth())return;
 if(!waveshareCanRestart()){server.send(409,"text/plain","Radio u OTA activa. Reintente en reposo.");return;}
 int source,offset,full;W4BPower::Calibration c;
 if(!powerInt(server.arg("source"),0,1,source)||!powerInt(server.arg("offset"),-200,200,offset)||!powerInt(server.arg("full"),4050,4250,full)){server.send(400,"text/plain","Calibracion fuera de rango");return;}
 c.source=uint8_t(source);c.offset=int16_t(offset);c.full=uint16_t(full);
 String ref=server.arg("reference");if(ref.length()){
  int mv;auto s=W4BPower::status();
  if(!powerInt(ref,2500,4500,mv)||!W4BPower::referenceOffset(s.raw,millis(),mv,c.offset)){server.send(400,"text/plain","Referencia no valida: conecte bateria, espere muestra y verifique diferencia maxima 200 mV");return;}
 }
 if(!W4BPower::save(c)){server.send(409,"text/plain","No se pudo guardar: LCD, radio, OTA o NVS");return;}powerJson();
}
bool liveLinked(){
 switch(mmdvmActiveMode){
 case MMDVM_MODE_YSF:case MMDVM_MODE_DMR2YSF:case MMDVM_MODE_NXDN2YSF:case MMDVM_MODE_P252YSF:return ysfLinked();
 case MMDVM_MODE_DSTAR:return dstarLinked();case MMDVM_MODE_M17:return m17Linked();
 case MMDVM_MODE_P25:case MMDVM_MODE_YSF2P25:return p25Link.linked();
 case MMDVM_MODE_NXDN:case MMDVM_MODE_DMR2NXDN:case MMDVM_MODE_YSF2NXDN:return nxdnLink.linked();
 case MMDVM_MODE_YSF2DMR:return dmrLoggedIn&&ysf2dmrTg;case MMDVM_MODE_NXDN2DMR:return dmrLoggedIn&&nxdn2dmrTg;case MMDVM_MODE_DMR:return dmrLoggedIn;default:return false;}
}
void liveStatus(){
 if(!desktopAuth())return;
 if(W4BOta::state()!=W4BOta::Idle||!W4BUI::resources(6500,1500,16384)){server.send(503,"text/plain","Radio / OTA / RAM");return;}
 W4BJsonAllocator alloc;JsonDocument d(&alloc);auto c=W4BLive::snapshot();auto t=W4BTerminal::status();auto m=W4BTerminal::meter();uint32_t now=millis();bool sta=WiFi.status()==WL_CONNECTED;
 d["ms"]=now;d["language"]=W4BAdmin::language();d["mode"]=mmdvmModeName(mmdvmActiveMode);d["linked"]=liveLinked();d["radioBusy"]=W4BUI::radioBusy();d["station"]=userCallsign;
 d["ram"]=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);d["minimum"]=heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);d["block"]=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);d["psram"]=ESP.getFreePsram();d["lcdMHz"]=waveshareLcdClockMHz();
 auto net=d["net"].to<JsonObject>();net["connected"]=sta;net["ap"]=softAPActive;net["ssid"]=sta?WiFi.SSID():String(softAPActive?"SoftAP":"");net["ip"]=sta?WiFi.localIP().toString():softAPActive?WiFi.softAPIP().toString():String("");net["gateway"]=sta?WiFi.gatewayIP().toString():String("");if(sta){net["rssi"]=WiFi.RSSI();net["channel"]=WiFi.channel();}net["rxPackets"]=c.rxPackets;net["txPackets"]=c.txPackets;net["rxBytes"]=c.rxBytes;net["txBytes"]=c.txBytes;net["txFailures"]=c.txFailures;
 auto r=d["radio"].to<JsonObject>();auto call=getDmrCallInfo();auto h=getDmrLastHeard();auto today=getDmrToday();bool on=call.active&&int32_t(call.displayUntil-now)>0;
 r["onAir"]=on;r["callsign"]=on?(call.callsign.length()?call.callsign:call.id):(h.callsign.length()?h.callsign:h.id);r["source"]=on?call.name:h.name;r["country"]=on?call.country:h.country;r["fromNetwork"]=on?call.fromNetwork:h.fromNetwork;r["hasCall"]=on||h.valid;r["dest"]=on?call.dest:h.dest;r["tg"]=on?call.talkgroup:h.talkgroup;r["slot"]=on?call.slot:h.slot;r["seconds"]=on?(now-call.startMillis)/1000:h.durationSec;
 if(h.valid&&h.berX10>=0)r["berLast"]=h.berX10/10.f;if(h.valid&&h.lossX10>=0)r["lossLast"]=h.lossX10/10.f;
 r["today"]=today.calls;r["rfToday"]=today.rfCalls;r["airSec"]=today.airSec;r["rfAirSec"]=today.rfAirSec;r["rxHz"]=dmrRxFreq;r["txHz"]=dmrTxFreq;
 auto modem=d["modem"].to<JsonObject>();bool fresh=modemPresent&&W4BLive::recentStatus(c,now);modem["present"]=modemPresent;modem["ready"]=mmdvmReady;modem["version"]=modemFirmwareVersion;modem["fresh"]=fresh;if(fresh){modem["ageMs"]=now-c.statusAt;modem["state"]=c.modemMode;modem["modes"]=c.modemModes;modem["flags"]=c.modemFlags;if(c.spaceValid)modem["space"]=c.space;}
 modem["rx"]=c.modemRx;modem["tx"]=c.modemTx;modem["replies"]=c.statusReplies;modem["naks"]=c.naks;modem["lost"]=c.lost;modem["drops"]=c.queueDrops;modem["underruns"]=c.underruns;modem["tot"]=rfTotHits;
 auto audio=d["audio"].to<JsonObject>();audio["enabled"]=t.enabled;audio["monitor"]=t.monitor;audio["agc"]=t.agc;audio["active"]=m.active;audio["tx"]=m.tx;audio["inputRms"]=m.inputRms;audio["inputPeak"]=m.inputPeak;audio["outputRms"]=m.outputRms;audio["outputPeak"]=m.outputPeak;audio["limited"]=m.limited;audio["gainQ8"]=m.gainQ8;audio["clips"]=m.inputClips;audio["codecUs"]=t.codecUs;audio["drops"]=t.drops;audio["played"]=t.played;audio["captured"]=t.captured;audio["error"]=t.error;audio["errorText"]=W4BTerminal::errorText(t.error);audio["txStage"]=t.txStage;audio["txHeap"]=t.txHeap;audio["txLargest"]=t.txLargest;audio["txStack"]=t.txStack;auto mic=W4BUI::micStats();audio["micL"]=mic.leftRms;audio["micR"]=mic.rightRms;audio["micPeakL"]=mic.leftPeak;audio["micPeakR"]=mic.rightPeak;audio["micChannel"]=mic.channel;audio["micClips"]=mic.clips;audio["micFrames"]=mic.frames;audio["micTest"]=W4BUI::micTestState();audio["micTestKind"]=uint8_t(W4BUI::micTestKind());
 auto io=W4BTerminal::interop();auto ys=ysfLocalStats();audio["txAgc"]=io.txAgc;audio["selectedMic"]=io.mic;audio["draining"]=W4BTerminal::draining();
 auto sc=waveshareScreenStatus();auto mods=d["screenModules"].to<JsonObject>();mods["transitions"]=sc.transitions;mods["requested"]=sc.requested;mods["active"]=sc.active;
 auto y=d["ysfLocal"].to<JsonObject>();y["calls"]=ys.calls;y["reflector"]=ys.reflector;y["active"]=ys.active;y["wide"]=ys.wide;y["legacy"]=ys.legacy;y["dgid"]=ys.dgid;y["attempts"]=ys.attempts;y["sent"]=ys.sent;y["failed"]=ys.failed;y["voice"]=ys.voice;y["padded"]=ys.padded;y["invalid"]=ys.invalid;y["late"]=ys.late;y["lateMaxMs"]=ys.lateMax;y["endReason"]=ys.reason;
 W4BHealth::stackSample(W4BHealth::WEB);
 auto health=d["health"].to<JsonObject>();auto reset=W4BHealth::resetReport();auto slots=W4BHealth::slots();
 health["reset"]=W4BHealth::reasonName(reset.reason);health["bootCount"]=reset.boots;health["lastFault"]=W4BHealth::reasonName(reset.faultReason);health["coreDumpBytes"]=reset.coreDumpBytes;
 auto checkpointJson=[](JsonObject obj,const W4BHealth::Checkpoint& c){obj["activity"]=W4BHealth::activityName(c.activity);obj["step"]=c.step;obj["version"]=String(c.version);obj["uptime"]=c.uptime;obj["ram"]=c.heap;obj["block"]=c.block;obj["dma"]=c.dma;obj["psram"]=c.psram;};
 checkpointJson(health["previous"].to<JsonObject>(),reset.last);checkpointJson(health["fault"].to<JsonObject>(),reset.fault);
 health["dmaBlock"]=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA);health["psramBlock"]=heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);health["running"]=slots.running;health["boot"]=slots.boot;
 auto otaSlots=health["slots"].to<JsonArray>();for(unsigned i=0;i<2;i++){auto slot=otaSlots.add<JsonObject>();slot["slot"]=i;slot["state"]=W4BHealth::stateName(slots.state[i]);slot["lastBootVersion"]=String(slots.version[i]);}
 auto stacks=health["stackMin"].to<JsonObject>();const char*names[]={"loop","lcd","web","audio","weather"};for(unsigned i=0;i<W4BHealth::TASK_COUNT;i++)stacks[names[i]]=W4BHealth::stackMin(W4BHealth::Task(i));
 sendDesktopJson(d);
}
#endif
void registerDesktopRoutes(){
#ifdef BOARD_WAVESHARE_4B
 server.on("/w4b-power",HTTP_GET,[](){if(desktopAuth()){++requestCount;server.sendHeader("Cache-Control","no-store");sendPage(getW4BPowerPageHTML,"text/html; charset=utf-8");}});
 server.on("/api/w4b-power",HTTP_GET,powerStatus);server.on("/api/w4b-power",HTTP_POST,powerPost);
 server.on("/w4b-live",HTTP_GET,[](){if(desktopAuth()){++requestCount;server.sendHeader("Cache-Control","no-store");sendPage(getW4BLivePageHTML,"text/html; charset=utf-8");}});
 server.on("/api/w4b-live",HTTP_GET,liveStatus);
#endif
server.on("/w4b-messages",HTTP_GET,[](){if(desktopAuth()){++requestCount;server.sendHeader("Cache-Control","no-store");sendPage(getW4BMessagesPageHTML,"text/html; charset=utf-8");}});server.on("/api/w4b-messages",HTTP_GET,messageStatus);server.on("/api/w4b-messages",HTTP_POST,messagePost);server.on("/api/w4b-lcd",HTTP_GET,desktopLcdStatus);server.on("/w4b-desktop",HTTP_GET,[](){if(desktopAuth()){++requestCount;server.sendHeader("Cache-Control","no-store");sendPage(getW4BDesktopPageHTML,"text/html; charset=utf-8");}});server.on("/api/w4b-debug",HTTP_GET,desktopStatus);server.on("/api/w4b-desktop",HTTP_POST,desktopPost);}
}
