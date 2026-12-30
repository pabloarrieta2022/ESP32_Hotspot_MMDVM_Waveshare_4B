#include "src/display/w4b_ui_settings.h"
#include "src/display/w4b_terminal.h"
#include "src/services/w4b_messages.h"
#include "src/display/w4b_desktop.h"
#include "src/display/w4b_relay_policy.h"
#include <nvs.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include "src/system/system_activity.h"
#include "src/system/system_logger.h"
#include "src/system/w4b_ota.h"
#include "src/mmdvm/mmdvm_dmr.h"
#include "src/mmdvm/mmdvm_mode.h"
#include "src/mmdvm/mmdvm_pocsag.h"
#include <atomic>
#include <freertos/semphr.h>
namespace W4BUI {
const City cities[]={
 {"Rosario",-32.95f,-60.67f},{"Buenos Aires",-34.60f,-58.38f},{"Cordoba",-31.42f,-64.19f},
 {"Santa Fe",-31.63f,-60.70f},{"Mendoza",-32.89f,-68.84f},{"Mar del Plata",-38.00f,-57.55f},
 {"Salta",-24.79f,-65.41f},{"Tucuman",-26.82f,-65.22f},{"Neuquen",-38.95f,-68.06f},
 {"Bariloche",-41.13f,-71.31f},{"Ushuaia",-54.80f,-68.30f},{"Posadas",-27.37f,-55.90f},
 {"Montevideo",-34.90f,-56.16f},{"Santiago",-33.45f,-70.67f},{"Sao Paulo",-23.55f,-46.63f},
 {"Madrid",40.42f,-3.70f},{"Ciudad de Mexico",19.43f,-99.13f},{"Miami",25.76f,-80.19f}
};
const uint8_t cityCount=sizeof(cities)/sizeof(cities[0]);

const char*const moduleNames[COUNT_MODULES]={"Globo","Reloj","Clima","Audio","IMU","Luz solar","Logo de inicio"};
static std::atomic<uint32_t> value{0},calibrate{0},volumePct{50},stamp{0};
static std::atomic<uint8_t> states[COUNT_MODULES];
static SemaphoreHandle_t saveMutex=nullptr;
static uint32_t started=0;
static std::atomic<uint32_t> favorites[6];
static char relayHost[32]={};static portMUX_TYPE relayMux=portMUX_INITIALIZER_UNLOCKED;
static std::atomic<uint8_t> fg{VIEW_WORLD},transient{COUNT_MODULES};
void setForeground(Foreground f){fg.store(f);}
Foreground foreground(){return Foreground(fg.load());}
bool wanted(Module m){return !(W4BTerminal::txFocus()&&(m==WEATHER||m==IMU))&&!runtimePaused(m)&&wants(m,settings(),foreground());}
bool claimTransient(Module m){uint8_t idle=COUNT_MODULES;return transient.compare_exchange_strong(idle,m);}
void releaseTransient(Module m){uint8_t held=m;transient.compare_exchange_strong(held,COUNT_MODULES);}
bool radioBusy(){auto t=W4BTerminal::status();return t.held||t.onAir||dmrCallOnAir()||dmrTxActive||dmrRfRxActive||pocsagTxInProgress||mmdvmModeSwitching();}

static uint32_t pack(Settings s){
 if(s.city>=cityCount)s.city=0;if(s.volume>100)s.volume=50;if(s.delayIndex>=IDLE_COUNT)s.delayIndex=DEFAULT_IDLE;
 if(!s.globe){s.imu=false;s.solar=false;}
 if(s.weather)s.idle=true;
 return (s.sound?1u:0u)|(s.satellite?2u:0u)|(s.solar?4u:0u)|(s.imu?8u:0u)|(s.idle?16u:0u)|(s.weather?32u:0u)|(s.boot?64u:0u)|(s.invertX?128u:0u)|(uint32_t(s.city)<<8)|(uint32_t(W4BTerminal::pctToOld(s.volume))<<14)|(uint32_t(s.delayIndex)<<21)|(s.invertY?1u<<18:0)|(s.voice?1u<<19:0)|(s.globe?1u<<20:0)|(s.region?1u<<24:0)|(s.chime?1u<<25:0)|(s.screenOff?1u<<26:0)|(s.key3?1u<<27:0)|(uint32_t(s.rotation&3)<<28)|(s.weatherPush?1u<<30:0)|(s.telemetry?1u<<31:0);
}
static Settings unpack(uint32_t v){
 Settings s;s.sound=v&1;s.satellite=v&2;s.solar=v&4;s.imu=v&8;s.idle=v&16;s.weather=v&32;s.boot=v&64;s.invertX=v&128;
 s.city=(v>>8)&63;s.volume=W4BTerminal::oldToPct((v>>14)&3);s.delayIndex=(v>>21)&7;s.invertY=v&(1u<<18);s.voice=v&(1u<<19);s.globe=v&(1u<<20);
 s.region=v&(1u<<24);s.chime=v&(1u<<25);s.screenOff=v&(1u<<26);s.key3=v&(1u<<27);s.rotation=(v>>28)&3;s.weatherPush=v&(1u<<30);s.telemetry=v&(1u<<31);if(s.city>=cityCount)s.city=0;if(s.volume>100)s.volume=50;return s;
}
void setState(Module m,ServiceState s){auto old=states[m].exchange(s);if(old!=s&&flag(DEVELOPER)){char b[80];snprintf(b,sizeof(b),"%s: %s",moduleNames[m],stateName(s));trace(m==WEATHER?TR_WEATHER:m==SOUND?TR_AUDIO:TR_RES,s==ERROR||s==LOW_MEMORY||s==UNAVAILABLE?TL_WARN:TL_DEBUG,b);}}
ServiceState state(Module m){auto st=ServiceState(states[m].load());return enabled(m,settings())||st==STOPPING?st:OFF;}
const char* stateName(ServiceState s){switch(s){case OFF:return "OFF";case WAITING:return "Espera";case RUNNING:return "Activo";case READY:return "Listo";case LOW_MEMORY:return "RAM baja";case UNAVAILABLE:return "No disp.";case STOPPING:return "Deteniendo";case SUSPENDED:return "En reposo";default:return "Error";}}
bool resources(size_t internal,size_t largest,size_t psram){return heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)>=internal&&heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)>=largest&&ESP.getFreePsram()>=psram;}
bool activationAllowed(){return millis()-started>=5000&&!W4BTerminal::txFocus()&&!radioBusy()&&W4BOta::state()==W4BOta::Idle;}
void beginSettings(){
 started=millis();saveMutex=xSemaphoreCreateMutex();beginDesktop();uint32_t v=pack(Settings{});nvs_handle_t h;bool migrated=false;
 if(nvs_open("mmdvm",NVS_READONLY,&h)==ESP_OK){
  if(nvs_get_u32(h,"w4b_mod60",&v)!=ESP_OK){
   uint32_t old=0;if(nvs_get_u32(h,"w4b_mod52",&old)==ESP_OK){Settings s=unpack(old);s.region=s.chime=true;v=pack(s);migrated=true;}else if(nvs_get_u32(h,"w4b_mod51",&old)==ESP_OK){
    Settings s=unpack(old);s.globe=s.idle=s.weather=true;s.solar=s.region=s.chime=true;s.delayIndex=DEFAULT_IDLE;v=pack(s);migrated=true;
   }
  }uint32_t f[6]={};size_t fsize=sizeof(f);if(nvs_get_blob(h,"w4b_tgfav",f,&fsize)==ESP_OK&&fsize==sizeof(f))for(int i=0;i<6;i++)favorites[i].store(f[i]);char stored[32]={};size_t cap=sizeof(stored);if(nvs_get_str(h,"w4b_wxrelay",stored,&cap)!=ESP_OK||!normalizeRelay(stored,relayHost,sizeof(relayHost)))relayHost[0]=0; nvs_close(h);
 }
 value.store(pack(unpack(v)));
 uint8_t vol=unpack(v).volume; if(nvs_open("mmdvm",NVS_READONLY,&h)==ESP_OK){uint8_t saved=0;if(nvs_get_u8(h,"w4b_volpct",&saved)==ESP_OK&&saved<=100)vol=saved;nvs_close(h);}
 volumePct=vol;W4BTerminal::begin();
 if(migrated){nvs_handle_t h;if(nvs_open("mmdvm",NVS_READWRITE,&h)==ESP_OK){nvs_set_u32(h,"w4b_mod60",value.load());nvs_commit(h);nvs_close(h);}addLogMessage("[W4B] Migracion: Mundo principal, reloj/clima 10 min");}
 auto reason=esp_reset_reason();
 if((reason==ESP_RST_PANIC||reason==ESP_RST_INT_WDT||reason==ESP_RST_TASK_WDT||reason==ESP_RST_WDT||reason==ESP_RST_BROWNOUT)&&anyEnabled(settings())){
  addLogMessage("[W4B Modular] Arranque seguro: solo globo en pausa temporal; ajustes preservados");
 }
 for(unsigned m=0;m<COUNT_MODULES;m++)states[m].store(enabled(Module(m),settings())?WAITING:OFF);
}
Settings settings(){auto s=unpack(value.load());s.volume=volumePct.load();return s;}
uint32_t settingStamp(){return stamp.load();}
static bool saveLocked(Settings s){
 if(s.volume>100)return false;
 uint32_t v=pack(s);if(v==value.load()&&s.volume==volumePct.load())return true;
 nvs_handle_t h;bool ok=false;
 if(nvs_open("mmdvm",NVS_READWRITE,&h)==ESP_OK){
  esp_err_t e=nvs_set_u32(h,"w4b_mod60",v);if(e==ESP_OK)e=nvs_set_u8(h,"w4b_volpct",s.volume);if(e==ESP_OK)e=nvs_commit(h);nvs_close(h);ok=e==ESP_OK;
  if(ok){auto before=unpack(value.load());auto after=unpack(v);for(unsigned m=0;m<COUNT_MODULES;m++)if(enabled(Module(m),before)!=enabled(Module(m),after))states[m].store(enabled(Module(m),after)?WAITING:OFF);value.store(v);volumePct=s.volume;stamp++;}
 }
 return ok;
}
bool save(const Settings&s){if(!saveMutex||xSemaphoreTake(saveMutex,pdMS_TO_TICKS(300))!=pdTRUE)return false;bool ok=saveLocked(s);xSemaphoreGive(saveMutex);return ok;}
bool setModule(Module m,bool en){
 if(m>=COUNT_MODULES||!saveMutex||xSemaphoreTake(saveMutex,pdMS_TO_TICKS(300))!=pdTRUE)return false;
 Settings s=settings();applyModule(s,m,en);
 bool ok=saveLocked(s);xSemaphoreGive(saveMutex);if(ok&&m==GLOBE&&en)resumeGlobeRecovery();return ok;
}
bool disableAll(){
 if(!W4BTerminal::disableRuntime())return false;auto mc=W4BMsg::config();if(mc.enabled&&(radioBusy()||W4BOta::state()!=W4BOta::Idle))return false;
 if(!saveMutex||xSemaphoreTake(saveMutex,pdMS_TO_TICKS(300))!=pdTRUE)return false;
 Settings s=settings();allOff(s);bool ok=saveLocked(s);xSemaphoreGive(saveMutex);if(ok&&mc.enabled){mc.enabled=0;ok=W4BMsg::save(mc);}return ok;
}
bool saveOptions(const Settings& desired){
 if(!saveMutex||xSemaphoreTake(saveMutex,pdMS_TO_TICKS(300))!=pdTRUE)return false;
 Settings s=settings();s.city=desired.city;s.volume=desired.volume;s.delayIndex=desired.delayIndex;s.satellite=desired.satellite;s.voice=desired.voice;s.invertX=desired.invertX;s.invertY=desired.invertY;s.region=desired.region;s.chime=desired.chime;s.screenOff=desired.screenOff;s.key3=desired.key3;s.rotation=desired.rotation;s.weatherPush=desired.weatherPush;s.telemetry=desired.telemetry;
 bool ok=saveLocked(s);xSemaphoreGive(saveMutex);return ok;
}
void weatherRelay(char* out,size_t cap){portENTER_CRITICAL(&relayMux);strlcpy(out,relayHost,cap);portEXIT_CRITICAL(&relayMux);}
bool setWeatherRelay(const char* host){
 char clean[32]={};if(!normalizeRelay(host,clean,sizeof(clean)))return false;
 if(!saveMutex||xSemaphoreTake(saveMutex,pdMS_TO_TICKS(300))!=pdTRUE)return false;
 bool ok=false;nvs_handle_t h;if(nvs_open("mmdvm",NVS_READWRITE,&h)==ESP_OK){esp_err_t e=nvs_set_str(h,"w4b_wxrelay",clean);if(e==ESP_OK)e=nvs_commit(h);ok=e==ESP_OK;nvs_close(h);}
 if(ok){portENTER_CRITICAL(&relayMux);strlcpy(relayHost,clean,sizeof(relayHost));portEXIT_CRITICAL(&relayMux);}xSemaphoreGive(saveMutex);return ok;
}
bool isFavoriteTg(uint32_t tg){if(!tg)return false;for(auto &f:favorites)if(f.load()==tg)return true;return false;}
bool toggleFavoriteTg(uint32_t tg){
 if(!tg||tg>16777215||radioBusy()||!saveMutex||xSemaphoreTake(saveMutex,pdMS_TO_TICKS(200))!=pdTRUE)return false;
 uint32_t f[6];int at=-1,empty=-1;for(int i=0;i<6;i++){f[i]=favorites[i].load();if(f[i]==tg)at=i;if(!f[i]&&empty<0)empty=i;}
 if(at>=0)f[at]=0;else if(empty>=0)f[empty]=tg;else{xSemaphoreGive(saveMutex);return false;}
 nvs_handle_t h;bool ok=false;if(nvs_open("mmdvm",NVS_READWRITE,&h)==ESP_OK){ok=nvs_set_blob(h,"w4b_tgfav",f,sizeof(f))==ESP_OK&&nvs_commit(h)==ESP_OK;nvs_close(h);}
 if(ok)for(int i=0;i<6;i++)favorites[i].store(f[i]);xSemaphoreGive(saveMutex);return ok;
}
void requestCalibration(){calibrate.store(1);}
bool takeCalibration(){return calibrate.exchange(0)!=0;}
}
