// Actual OTA state machine compiled with IDF mock. Real app bytes; IDF crypto result simulated.
#include "src/system/w4b_ota.h"
#include "esp_image_format.h"
#include <cassert>
#include <vector>
#include <fstream>
#include <iterator>
#include <cstdio>
volatile bool espFirmwareUpdateActive=false,espFirmwareReadyToFlash=false,firmwareReadyMessageActive=false;
volatile int espFirmwareUpdateProgress=0;
volatile unsigned long espFirmwareBytesTotal=0,espFirmwareBytesWritten=0;
bool arduinoOtaEnabled=false;String arduinoOtaPassword;
static bool onAir=false,failImage=false;
static unsigned bootCalls=0,abortCalls=0;static std::vector<uint8_t> flash;
static esp_partition_t run={0,0x10,0x20000,0x600000,"app0"},target={0,0x11,0x620000,0x600000,"app1"};
bool dmrCallOnAir(){return onAir;}
const esp_partition_t* esp_ota_get_running_partition(){return &run;}
const esp_partition_t* esp_ota_get_next_update_partition(const esp_partition_t*){return &target;}
esp_err_t esp_ota_begin(const esp_partition_t*p,size_t,esp_ota_handle_t*h){assert(p==&target);flash.clear();*h=1;return 0;}
esp_err_t esp_ota_write(esp_ota_handle_t,const void*d,size_t n){auto p=(const uint8_t*)d;flash.insert(flash.end(),p,p+n);return 0;}
esp_err_t esp_ota_abort(esp_ota_handle_t){abortCalls++;return 0;}
esp_err_t esp_ota_end(esp_ota_handle_t){return failImage?1:0;}
esp_err_t esp_ota_set_boot_partition(const esp_partition_t*p){assert(p==&target);bootCalls++;return 0;}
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
 if(argc==3){flash=app;onAir=true;assert(!selectPrevious(err));onAir=false;failImage=true;assert(!selectPrevious(err));failImage=false;
  auto it=std::search(flash.begin(),flash.end(),marker.begin(),marker.end()); // marker declared below in main
  assert(it!=flash.end());*(it+12)='x';assert(!selectPrevious(err));flash=app;assert(selectPrevious(err)&&bootCalls==1);puts("PASS: previous partition validation rejects RF busy, corrupt and foreign images");return 0;
 }
 assert(!activate(Web,err));assert(bootCalls==0);
 onAir=true;assert(!begin(Web,app.size(),err));onAir=false;
 assert(begin(Web,app.size(),err));assert(!begin(Arduino,app.size(),err));
 assert(write(Web,app.data(),7,err));assert(!finish(Web,err));assert(state()==Idle);assert(abortCalls>0);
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
