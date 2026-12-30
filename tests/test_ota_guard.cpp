// Actual OTA state machine compiled with IDF mock. Real app bytes; IDF crypto result simulated.
#include "src/system/w4b_ota.h"
#include "esp_image_format.h"
#include <cassert>
#include <vector>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <WiFi.h>
volatile bool espFirmwareUpdateActive=false,espFirmwareReadyToFlash=false,firmwareReadyMessageActive=false;
volatile int espFirmwareUpdateProgress=0;
volatile unsigned long espFirmwareBytesTotal=0,espFirmwareBytesWritten=0;
bool arduinoOtaEnabled=false;String arduinoOtaPassword;
static bool onAir=false,failImage=false,quietReady=true;
namespace W4BOta { bool hostNoCache=false; }
static uint32_t now=0;static bool displayReady=false,markFail=false;static unsigned markCalls=0;
static esp_ota_img_states_t imageState=ESP_OTA_IMG_PENDING_VERIFY;static esp_err_t stateResult=ESP_OK;
MockWiFi WiFi;bool softAPActive=false;
uint32_t millis(){return now;}
bool waveshareDisplayReady(){return displayReady;}
esp_err_t esp_ota_get_state_partition(const esp_partition_t*,esp_ota_img_states_t*out){*out=imageState;return stateResult;}
esp_err_t esp_ota_mark_app_valid_cancel_rollback(){assert(W4BOta::displayMustPark()&&W4BOta::state()==W4BOta::Confirming);++markCalls;if(markFail)return 1;imageState=ESP_OTA_IMG_VALID;return ESP_OK;}

static unsigned beginCalls=0,quietCalls=0;
bool waveshareWaitForOtaQuiet(){++quietCalls;return quietReady;}
static unsigned bootCalls=0,abortCalls=0;static std::vector<uint8_t> flash;
static esp_partition_t run={0,0x10,0x20000,0x600000,"app0"},target={0,0x11,0x620000,0x600000,"app1"};
bool dmrCallOnAir(){return onAir;}
const esp_partition_t* esp_ota_get_running_partition(){return &run;}
static bool bootOther=false;
const esp_partition_t* esp_ota_get_boot_partition(){return bootOther?&target:&run;}
const esp_partition_t* esp_ota_get_next_update_partition(const esp_partition_t*){return &target;}
esp_err_t esp_ota_begin(const esp_partition_t*p,size_t,esp_ota_handle_t*h){assert(W4BOta::displayMustPark());assert(p==&target);++beginCalls;flash.clear();*h=1;return 0;}
esp_err_t esp_ota_write(esp_ota_handle_t,const void*d,size_t n){assert(W4BOta::displayMustPark());auto p=(const uint8_t*)d;flash.insert(flash.end(),p,p+n);return 0;}
esp_err_t esp_ota_abort(esp_ota_handle_t){abortCalls++;return 0;}
esp_err_t esp_ota_end(esp_ota_handle_t){assert(W4BOta::displayMustPark());return failImage?1:0;}
esp_err_t esp_ota_set_boot_partition(const esp_partition_t*p){assert(W4BOta::displayMustPark());assert(p==&target);bootCalls++;return 0;}
esp_err_t esp_partition_read(const esp_partition_t*,size_t off,void*buf,size_t n){if(off+n>flash.size())return 1;memcpy(buf,flash.data()+off,n);return 0;}
esp_err_t esp_image_verify(int,const esp_partition_pos_t*p,esp_image_metadata_t*m){
 if(failImage||flash.size()<24)return 1;
 memcpy(&m->image,flash.data(),24);size_t off=24;
 for(int i=0;i<m->image.segment_count;i++){
  if(off+8>flash.size())return 1;
  memcpy(&m->segments[i],flash.data()+off,8);off+=8;m->segment_data[i]=p->offset+off;off+=m->segments[i].data_len;
  if(off>flash.size())return 1;
 }
 m->image_len=(off+16)/16*16+32;return 0;
}
static bool receive(W4BOta::Owner who,std::vector<uint8_t>&app,String&e){
 if(!W4BOta::begin(who,app.size(),e))return false;
 for(size_t off=0;off<app.size();){size_t n=std::min((size_t)997,app.size()-off);if(!W4BOta::write(who,app.data()+off,n,e))return false;off+=n;}
 return W4BOta::finish(who,e);
}
int main(int argc,char **argv){
 assert(argc==2||argc==3);std::ifstream f(argv[1],std::ios::binary);std::vector<uint8_t> app((std::istreambuf_iterator<char>(f)),{});
 using namespace W4BOta;String err;const std::string marker="MMDVM-BOARD:waveshare-4b;";
 assert(app.size()>1024);
 if(argc==3){flash=app;
#ifdef W4B_HOST_OTA_QUIET
 quietReady=false;assert(!selectPrevious(err));assert(bootCalls==0&&state()==Idle&&quietCalls==1);quietReady=true;
#endif
 onAir=true;assert(!selectPrevious(err));onAir=false;failImage=true;assert(!selectPrevious(err));failImage=false;
  auto it=std::search(flash.begin(),flash.end(),marker.begin(),marker.end()); // marker declared below in main
  assert(it!=flash.end());*(it+12)='x';assert(!selectPrevious(err));flash=app;assert(selectPrevious(err)&&bootCalls==1);puts("PASS: previous partition validation rejects RF busy, corrupt and foreign images");return 0;
 }
 // Boot confirmation must not need any network or reflector.
 now=59999;displayReady=true;validateRunningAfterBoot();assert(!experimentalTestReady()&&!markCalls);
 assert(!begin(Web,app.size(),err,true)&&!beginCalls&&!quietCalls&&!progress().cache);
 now=60000;displayReady=false;validateRunningAfterBoot();assert(!markCalls);
 displayReady=true;onAir=true;assert(!confirmRunning(err)&&!markCalls);onAir=false;
 quietReady=false;assert(!confirmRunning(err)&&!markCalls&&!displayMustPark());quietReady=true;
 assert(bootStatus().pending&&bootStatus().canConfirm&&!bootStatus().allowed);
 now=70000;markFail=true;validateRunningAfterBoot();assert(markCalls==1&&!experimentalTestReady()&&!bootStatus().allowed);
 now+=9999;validateRunningAfterBoot();assert(markCalls==1);
 now+=1;markFail=false;validateRunningAfterBoot();assert(markCalls==2&&bootStatus().allowed&&!displayMustPark());
 now=120000;assert(experimentalTestReady());
 bootOther=true;assert(!bootStatus().allowed&&!begin(Web,app.size(),err,true));bootOther=false;
 for(auto bad:{ESP_OTA_IMG_NEW,ESP_OTA_IMG_ABORTED,ESP_OTA_IMG_INVALID,ESP_OTA_IMG_PENDING_VERIFY}){
  imageState=bad;assert(!experimentalTestReady()&&!bootStatus().allowed&&!begin(Web,app.size(),err,true));
 }
 imageState=ESP_OTA_IMG_VALID;stateResult=1;assert(!experimentalTestReady()&&!bootStatus().allowed);
 stateResult=ESP_ERR_NOT_FOUND;assert(experimentalTestReady()&&bootStatus().allowed);stateResult=ESP_OK;
 puts("PASS: boot preflight, offline probation, quiet ACK, confirmation retry, actual state, wrong boot slot and wired install");
 assert(!activate(Web,err));assert(bootCalls==0);
#ifdef W4B_HOST_OTA_QUIET
 unsigned q=quietCalls,b=beginCalls;
 quietReady=false;assert(begin(Web,app.size(),err,true));
 assert(!displayMustPark()&&progress().phase==1&&progress().cache==app.size());
 assert(write(Web,app.data(),997,err));assert(progress().received==997&&progress().written==0&&flash.empty()&&beginCalls==b&&quietCalls==q);
 assert(cancel(Web)&&!displayMustPark()&&progress().cache==0);
 assert(begin(Web,app.size(),err,true));assert(write(Web,app.data(),app.size(),err));
 assert(!finish(Web,err));assert(state()==Idle&&flash.empty()&&!displayMustPark()&&beginCalls==b&&quietCalls==q+1);quietReady=true;
 q=quietCalls;assert(begin(Web,app.size(),err,true));assert(write(Web,app.data(),app.size(),err));
 assert(progress().received==app.size()&&progress().written==0&&!displayMustPark()&&quietCalls==q);
 assert(finish(Web,err));assert(state()==StagedWeb&&!displayMustPark()&&progress().phase==4&&progress().written==app.size()&&flash==app&&quietCalls==q+1);
 puts("PASS: full PSRAM staging has zero flash writes while receiving, exactly one quiet interval through validation, exact image bytes and LCD release");
 quietReady=false;assert(!activate(Web,err));assert(bootCalls==0&&state()==Idle);quietReady=true;
 hostNoCache=true;q=quietCalls;assert(begin(Web,app.size(),err));assert(progress().cache==0&&!displayMustPark());
 assert(write(Web,app.data(),7,err));assert(quietCalls==q&&!displayMustPark());
 assert(write(Web,app.data()+7,app.size()-7,err));assert(quietCalls==q+1&&displayMustPark()&&progress().written<=app.size()&&app.size()-progress().written<4096);
 assert(finish(Web,err)&&quietCalls==q+1&&!displayMustPark()&&flash==app);assert(cancel(Web));
 q=quietCalls;assert(begin(Web,app.size(),err,true));quietReady=false;
 assert(!write(Web,app.data(),997,err)&&state()==Idle&&!displayMustPark()&&quietCalls==q+1);quietReady=true;
 hostNoCache=false;
 puts("PASS: low PSRAM streaming fallback uses one quiet interval, refuses missing ACK before writes and preserves previous boot");
#endif
 onAir=true;assert(!begin(Web,app.size(),err,true));onAir=false;
 assert(begin(Web,app.size(),err,true));assert(!begin(Arduino,app.size(),err));
 assert(write(Web,app.data(),7,err));assert(!finish(Web,err));assert(state()==Idle);
 assert(begin(Arduino,app.size(),err));assert(write(Arduino,app.data(),997,err));assert(!finish(Arduino,err));assert(abortCalls>0&&state()==Idle);
 assert(receive(Web,app,err));assert(state()==StagedWeb&&bootCalls==0);
 assert(!activate(Arduino,err));assert(cancel(Web));assert(bootCalls==0);
 auto foreign=app;
 auto it=std::search(foreign.begin(),foreign.end(),marker.begin(),marker.end());assert(it!=foreign.end());*(it+12)='x';
 assert(!receive(Web,foreign,err));assert(state()==Idle&&bootCalls==0);
 auto wrongChip=app;wrongChip[12]=0;assert(!receive(Arduino,wrongChip,err));
 failImage=true;assert(!receive(Arduino,app,err));failImage=false;
 assert(receive(Arduino,app,err));assert(bootCalls==0);onAir=true;assert(!activate(Arduino,err));onAir=false;
 assert(activate(Arduino,err)&&bootCalls==1&&state()==Rebooting);
 printf("PASS actual C++ guard: owner lock, partial header, RF busy, truncated, foreign, wrong chip, mock verification failure, stage, cancel, activate.\n");
}
