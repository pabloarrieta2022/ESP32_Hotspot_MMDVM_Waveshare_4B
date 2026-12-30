#include "src/system/w4b_health.h"
#if defined(BOARD_WAVESHARE_4B)
#include <Arduino.h>
#include <Preferences.h>
#include <esp_attr.h>
#include <esp_system.h>
#include <esp_ota_ops.h>
#include <esp_core_dump.h>
#include <esp_heap_caps.h>
#include <atomic>
#include <cstring>
#include "src/system/w4b_ota.h"
#include "src/system/system_logger.h"
#include "src/display/w4b_ui_settings.h"
extern String firmwareVersion;
namespace W4BHealth {
namespace {
constexpr uint32_t MAGIC=0x57424835u, PERSIST=0x57424851u;
constexpr uint32_t CAPS=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
RTC_NOINIT_ATTR Checkpoint retained;
struct FaultRecord{uint32_t magic,reason;Checkpoint data;};
RTC_NOINIT_ATTR FaultRecord rtcFault;
struct Persist {uint32_t magic; ResetReport report;};
ResetReport report{};
Slots saved{}; // initialized explicitly in begin
std::atomic<uint32_t> stackLow[TASK_COUNT]{};
portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
bool initialized=false,stored=false;
char currentVersion[48]{};
bool abnormal(uint32_t r){return r==ESP_RST_PANIC||r==ESP_RST_INT_WDT||r==ESP_RST_TASK_WDT||r==ESP_RST_WDT||r==ESP_RST_BROWNOUT;}
int8_t indexFor(const esp_partition_t*p){return p&&p->subtype==ESP_PARTITION_SUBTYPE_APP_OTA_0?0:p&&p->subtype==ESP_PARTITION_SUBTYPE_APP_OTA_1?1:-1;}
void refreshSlots(){
 Slots x{};x.running=indexFor(esp_ota_get_running_partition());x.boot=indexFor(esp_ota_get_boot_partition());
 portENTER_CRITICAL(&mux);memcpy(x.version,saved.version,sizeof(x.version));portEXIT_CRITICAL(&mux);
 for(unsigned i=0;i<2;i++){
  x.state[i]=254;auto p=esp_partition_find_first(ESP_PARTITION_TYPE_APP,esp_partition_subtype_t(ESP_PARTITION_SUBTYPE_APP_OTA_0+i),nullptr);
  if(p){esp_ota_img_states_t state;auto result=esp_ota_get_state_partition(p,&state);x.state[i]=result==ESP_OK?uint8_t(state):result==ESP_ERR_NOT_FOUND?255:254;}
 }
 portENTER_CRITICAL(&mux);saved=x;portEXIT_CRITICAL(&mux);
}
}
const char* reasonName(uint32_t r){switch(r){case ESP_RST_POWERON:return "POWER ON";case ESP_RST_EXT:return "EXTERNAL";case ESP_RST_SW:return "SOFTWARE";case ESP_RST_PANIC:return "PANIC";case ESP_RST_INT_WDT:return "INT WDT";case ESP_RST_TASK_WDT:return "TASK WDT";case ESP_RST_WDT:return "WDT";case ESP_RST_DEEPSLEEP:return "DEEP SLEEP";case ESP_RST_BROWNOUT:return "BROWNOUT";case ESP_RST_SDIO:return "SDIO";default:return "UNKNOWN";}}
const char* activityName(uint8_t a){switch(a){case BOOT:return "BOOT";case PTT:return "PTT";case OTA:return "OTA";case PCM:return "PCM";default:return "IDLE";}}
const char* stateName(uint8_t s){switch(s){case 0:return "NEW";case 1:return "PENDING";case 2:return "VALID";case 3:return "INVALID";case 4:return "ABORTED";case 255:return "NO STATE";default:return "UNKNOWN";}}
void checkpoint(Activity a,uint8_t step){
 if(!initialized)return;
 Checkpoint c{};c.magic=MAGIC;c.uptime=millis();c.heap=heap_caps_get_free_size(CAPS);c.block=heap_caps_get_largest_free_block(CAPS);
 c.dma=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA);c.psram=ESP.getFreePsram();c.activity=a;c.step=step;memcpy(c.version,currentVersion,sizeof(c.version));
 portENTER_CRITICAL(&mux);retained=c;portEXIT_CRITICAL(&mux);
}
void begin(){
 if(initialized)return;
 report.reason=esp_reset_reason();
 // RTC may be lost on power removal. Only use checked marker and bounds.
 if(retained.magic==MAGIC&&retained.activity<=PCM){report.last=retained;report.last.version[sizeof(report.last.version)-1]=0;}
 Preferences p;Persist old{};
 if(p.begin("mmdvm",true)){
  if(p.getBytesLength("w4b_bootdiag")==sizeof(old))p.getBytes("w4b_bootdiag",&old,sizeof(old));
  for(unsigned i=0;i<2;i++){String key=String("fw_app")+String(i);String v=p.getString(key.c_str(),"");strlcpy(saved.version[i],v.c_str(),sizeof(saved.version[i]));}
  p.end();
 }
 if(old.magic==PERSIST){report.boots=old.report.boots;report.fault=old.report.fault;report.fault.version[sizeof(report.fault.version)-1]=0;report.faultReason=old.report.faultReason;}
 ++report.boots;
 if(rtcFault.magic==MAGIC&&abnormal(rtcFault.reason)&&rtcFault.data.activity<=PCM){report.fault=rtcFault.data;report.fault.version[sizeof(report.fault.version)-1]=0;report.faultReason=rtcFault.reason;}
 if(abnormal(report.reason)){report.fault=report.last;report.faultReason=report.reason;rtcFault={MAGIC,report.reason,report.last};}
 size_t addr=0,bytes=0;if(esp_core_dump_image_get(&addr,&bytes)==ESP_OK)report.coreDumpBytes=bytes;
 strlcpy(currentVersion,firmwareVersion.c_str(),sizeof(currentVersion));initialized=true;
 refreshSlots();checkpoint(BOOT,1);
 char line[220];snprintf(line,sizeof line,"[W4B HEALTH] Reset=%s (%lu), previous=%s %s/%u uptime=%lu heap=%lu block=%lu DMA=%lu, running=%d boot=%d states=%s/%s",reasonName(report.reason),(unsigned long)report.reason,report.last.version,activityName(report.last.activity),report.last.step,(unsigned long)report.last.uptime,(unsigned long)report.last.heap,(unsigned long)report.last.block,(unsigned long)report.last.dma,saved.running,saved.boot,stateName(saved.state[0]),stateName(saved.state[1]));addLogMessage(line);
}
void stackSample(Task t){if(t>=TASK_COUNT)return;uint32_t n=uxTaskGetStackHighWaterMark(nullptr),old=stackLow[t].load();while((!old||n<old)&&!stackLow[t].compare_exchange_weak(old,n)){}}
uint32_t stackMin(Task t){return t<TASK_COUNT?stackLow[t].load():0;}
void poll(){
 if(!initialized||W4BOta::state()!=W4BOta::Idle)return;
 static uint32_t last=0;uint32_t now=millis();if(now-last<5000)return;last=now;stackSample(MAIN);
 if(W4BUI::radioBusy())return;
 static uint32_t slotAt=0;if(!slotAt||now-slotAt>=30000){slotAt=now;refreshSlots();}
 uint8_t a;portENTER_CRITICAL(&mux);a=retained.activity;portEXIT_CRITICAL(&mux);
 if(a==IDLE||a==BOOT||a==OTA)checkpoint(IDLE,0);
 // One persistent write per stable boot, not per sample/panic. No credentials recorded.
 if(!stored&&now>=30000){Persist rec{PERSIST,report};Preferences p;if(p.begin("mmdvm",false)){stored=p.putBytes("w4b_bootdiag",&rec,sizeof(rec))==sizeof(rec);p.end();}}
}
ResetReport resetReport(){return report;}
Slots slots(){Slots x;portENTER_CRITICAL(&mux);x=saved;portEXIT_CRITICAL(&mux);return x;}
}
#endif
