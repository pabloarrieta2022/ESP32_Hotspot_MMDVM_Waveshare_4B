#include "src/system/w4b_ota.h"
#include "src/system/fw_board_check.h"
#include "src/system/system_activity.h"
#include "src/system/system_logger.h"
#include <esp_ota_ops.h>
#include <esp_image_format.h>
#include <esp_app_desc.h>
#include <nvs.h>
#include <atomic>
#include <cstring>
#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#include "src/system/w4b_health.h"
#include "src/display/w4b_ui_settings.h"
#endif
#if defined(BOARD_WAVESHARE_4B) && (defined(ESP_PLATFORM) || defined(W4B_HOST_OTA_QUIET))
#include "src/display/waveshare_display.h"
#endif
#ifdef CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
#include "src/display/waveshare_display.h"
#endif
extern volatile bool espFirmwareUpdateActive,espFirmwareReadyToFlash,firmwareReadyMessageActive;
extern volatile int espFirmwareUpdateProgress;
extern volatile unsigned long espFirmwareBytesTotal,espFirmwareBytesWritten;
extern bool arduinoOtaEnabled;
extern String arduinoOtaPassword;
namespace W4BOta {
static std::atomic<int> owner{Idle};
static const esp_partition_t* target=nullptr;
static esp_ota_handle_t handle=0;
static bool opened=false;
static size_t total=0,received=0;
static uint8_t header[sizeof(esp_image_header_t)+sizeof(esp_image_segment_header_t)+sizeof(uint32_t)];
static bool headerOK=false;
static std::atomic<bool> parkLCD{false};
static std::atomic<uint32_t> persisted{0},receivedPublic{0},totalPublic{0},bufferPublic{0};
static std::atomic<uint8_t> phase{0}; // 1 receiving, 2 writing, 3 verifying, 4 staged, 5 activation, 6 boot confirmation
static uint8_t* uploadCache=nullptr;
static uint8_t* flashBlock=nullptr;
static uint32_t startedAt=0,flashAt=0,verifyAt=0;
static size_t cacheCapacity=0,cacheUsed=0,flashUsed=0;
static std::atomic<int> confirmError{ESP_OK};
constexpr uint32_t BOOT_PROBATION=60000;
static void setPhase(uint8_t p){
 phase=p;
#ifdef ESP_PLATFORM
 W4BHealth::checkpoint(W4BHealth::OTA,p);
#endif
}
bool displayMustPark(){return parkLCD.load();}
Progress progress(){return {phase.load(),receivedPublic.load(),persisted.load(),totalPublic.load(),bufferPublic.load(),parkLCD.load()};}
static void releaseDisplay(){parkLCD=false;}
static void freeCache(){free(uploadCache);uploadCache=nullptr;cacheUsed=cacheCapacity=0;bufferPublic=0;}
static void allocateCache(size_t n){
 // All-or-nothing: never cycle the LCD/flash driver between partial batches.
 // Only Web may stage the entire image. No internal heap fallback.
#ifdef ESP_PLATFORM
 const uint32_t caps=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
 if(heap_caps_get_free_size(caps)>=n+1048576&&heap_caps_get_largest_free_block(caps)>=n)
  uploadCache=(uint8_t*)heap_caps_malloc(n,caps);
#else
 #ifdef W4B_HOST_OTA_QUIET
 extern bool hostNoCache;
 if(!hostNoCache)uploadCache=(uint8_t*)malloc(n);
 #else
 uploadCache=(uint8_t*)malloc(n);
 #endif
#endif
 if(uploadCache)cacheCapacity=n;
 bufferPublic=cacheCapacity;
}
static std::atomic<bool> configured{false};
int state(){return owner.load();}
static bool fixedPartition(const esp_partition_t *p) {
 return p&&p->type==ESP_PARTITION_TYPE_APP&&p->size==0x600000&&
 ((p->subtype==ESP_PARTITION_SUBTYPE_APP_OTA_0&&p->address==0x20000)||
 (p->subtype==ESP_PARTITION_SUBTYPE_APP_OTA_1&&p->address==0x620000));
}
static bool radioIdle(){
#ifdef ESP_PLATFORM
 return !W4BUI::radioBusy();
#else
 return !dmrCallOnAir();
#endif
}
BootStatus bootStatus(){
 const auto *r=esp_ota_get_running_partition(),*b=esp_ota_get_boot_partition();
 BootStatus s{r?r->label:"?",b?b->label:"?","UNKNOWN",false,false,false,0,confirmError.load()};
 if(!fixedPartition(r)||!fixedPartition(b)) {s.imageState="INCOMPATIBLE";return s;}
 if(r->address!=b->address){s.imageState="RESTART_REQUIRED";return s;}
#ifdef CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
 esp_ota_img_states_t status=ESP_OTA_IMG_UNDEFINED;
 auto result=esp_ota_get_state_partition(r,&status);
 if(result==ESP_ERR_NOT_FOUND){s.imageState="NO_METADATA";s.allowed=true;return s;}
 if(result!=ESP_OK){s.imageState="READ_ERROR";return s;}
 switch(status){
  case ESP_OTA_IMG_VALID:s.imageState="VALID";s.allowed=true;break;
  case ESP_OTA_IMG_UNDEFINED:s.imageState="UNDEFINED";s.allowed=true;break;
  case ESP_OTA_IMG_PENDING_VERIFY:
   s.imageState="PENDING_VERIFY";s.pending=true;
   s.remaining=millis()<BOOT_PROBATION?(BOOT_PROBATION-millis()+999)/1000:0;
   s.canConfirm=!s.remaining&&waveshareDisplayReady()&&radioIdle();
   break;
  case ESP_OTA_IMG_NEW:s.imageState="NEW";break;
  case ESP_OTA_IMG_INVALID:s.imageState="INVALID";break;
  case ESP_OTA_IMG_ABORTED:s.imageState="ABORTED";break;
  default:break;
 }
#else
 s.imageState="ROLLBACK_DISABLED";s.allowed=true;
#endif
 return s;
}
static void clear(){
 if(opened)esp_ota_abort(handle);
 free(flashBlock);flashBlock=nullptr;flashUsed=0;
 opened=false;target=nullptr;received=0;total=0;headerOK=false;freeCache();
 espFirmwareUpdateActive=false;espFirmwareReadyToFlash=false;firmwareReadyMessageActive=false;
 phase=0;releaseDisplay();owner.store(Idle);
#ifdef ESP_PLATFORM
 W4BHealth::checkpoint(W4BHealth::IDLE,0);
#endif
}
static bool fail(String &error,const String &reason){error=reason;addLogMessage("[W4B OTA] Rechazado: "+reason);clear();return false;}
static bool quietDisplay(){
 parkLCD=true;
#if defined(BOARD_WAVESHARE_4B) && (defined(ESP_PLATFORM) || defined(W4B_HOST_OTA_QUIET))
 return waveshareWaitForOtaQuiet();
#else
 return true;
#endif
}
static bool openFlash(String &error){
 if(!radioIdle())return fail(error,"Radio activa. Espere fin de llamada");
 if(!bootStatus().allowed)return fail(error,"Arranque no confirmado. Consulte estado OTA");
 if(!quietDisplay())return fail(error,"LCD/audio no llego a modo seguro OTA");
 if(!radioIdle()||!bootStatus().allowed)return fail(error,"Estado de radio o arranque cambio");
#ifdef ESP_PLATFORM
 flashBlock=(uint8_t*)heap_caps_malloc(4096,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
#else
 flashBlock=(uint8_t*)malloc(4096);
#endif
 if(!flashBlock)return fail(error,"RAM interna insuficiente para escritura OTA");
 flashAt=millis();
 esp_err_t e=esp_ota_begin(target,OTA_WITH_SEQUENTIAL_WRITES,&handle);
 if(e!=ESP_OK)return fail(error,"No se pudo iniciar OTA: "+String(esp_err_to_name(e)));
 opened=true;
 addLogMessage("[W4B OTA] Escribiendo particion inactiva "+String(target->label));
 return true;
}
bool begin(Owner who,size_t expected,String &error,bool bufferWhole){
 int idle=Idle;
 if((who!=Web&&who!=Arduino)||!owner.compare_exchange_strong(idle,who)){error="Hay otra actualizacion pendiente";return false;}
 if(!radioIdle())return fail(error,"Radio activa. Intente cuando este en reposo");
 auto boot=bootStatus();
 if(!boot.allowed)return fail(error,"OTA bloqueada: "+String(boot.imageState)+". Confirme el arranque en Firmware antes de cargar.");
 const auto *running=esp_ota_get_running_partition();
 target=esp_ota_get_next_update_partition(nullptr);
 if(!fixedPartition(running)||!fixedPartition(target)||target->address==running->address)return fail(error,"Tabla de particiones incompatible");
 if(expected<1024||expected>target->size)return fail(error,"Tamano de archivo invalido (maximo 6 MiB)");
 startedAt=millis();flashAt=verifyAt=0;total=expected;received=0;headerOK=false;persisted=0;receivedPublic=0;totalPublic=expected;
 if(who==Web&&bufferWhole)allocateCache(expected);
 espFirmwareUpdateActive=true;espFirmwareReadyToFlash=false;firmwareReadyMessageActive=false;
 espFirmwareUpdateProgress=0;espFirmwareBytesTotal=total;espFirmwareBytesWritten=0;
 setPhase(1);
 if(uploadCache){
  addLogMessage("[W4B OTA] Recepcion en PSRAM completa: "+String(uint32_t(cacheCapacity))+" bytes");
  return true;
 }
 // Low/fragmented PSRAM or native OTA: a single uninterrupted safe stream.
 // Defer opening flash until the incoming application header has passed the guard.
 addLogMessage("[W4B OTA] Recepcion directa; LCD en pausa durante escritura");
 return true;
}
static bool flushFlashBlock(String &error){
 if(!flashUsed)return true;
 size_t n=flashUsed;
 esp_err_t e=esp_ota_write(handle,flashBlock,n);
 if(e!=ESP_OK)return fail(error,"Error de escritura en flash: "+String(esp_err_to_name(e)));
 flashUsed=0;persisted.fetch_add(n);
#ifdef ESP_PLATFORM
 if((persisted.load()&65535)==0)vTaskDelay(1);
#endif
 return true;
}
static bool writeFlash(const uint8_t* data,size_t size,String &error){
 for(size_t off=0;off<size;){
  size_t n=std::min(size_t(4096)-flashUsed,size-off);
  memcpy(flashBlock+flashUsed,data+off,n);flashUsed+=n;off+=n;
  if(flashUsed==4096&&!flushFlashBlock(error))return false;
 }
 return true;
}
static void preFlashNotice(){
 setPhase(2);
#ifdef ESP_PLATFORM
 // Once per update, allow the pre-flash notice to be displayed.
 // Do not restore or redraw RGB between individual flash writes.
 vTaskDelay(pdMS_TO_TICKS(1800));
#endif
}
static bool writeCachedImage(String &error){
 if(!uploadCache||cacheUsed!=total)return fail(error,"Cache OTA incompleta");
 preFlashNotice();
 if(!openFlash(error))return false;
 if(!writeFlash(uploadCache,cacheUsed,error))return false;
 freeCache();
 return true;
}
static bool storeBytes(const uint8_t* data,size_t size,String &error){
 if(!uploadCache){
  if(!opened){preFlashNotice();if(!openFlash(error))return false;}
  return writeFlash(data,size,error);
 }
 if(size>cacheCapacity-cacheUsed)return fail(error,"Cache OTA excedida");
 if(size)memcpy(uploadCache+cacheUsed,data,size);
 cacheUsed+=size;
 return true;
}
bool write(Owner who,const uint8_t*data,size_t size,String &error){
 if(state()!=who||!total){error="No hay carga activa";return false;}
 if(size>total-received)return fail(error,"Archivo excede tamano anunciado");
 if(!headerOK){
  size_t take=std::min(size,sizeof(header)-received);
  memcpy(header+received,data,take);received+=take;data+=take;size-=take;
  if(received<sizeof(header)){receivedPublic=received;espFirmwareBytesWritten=received;return true;}
  esp_image_header_t h;memcpy(&h,header,sizeof(h));
  uint32_t desc;memcpy(&desc,header+sizeof(esp_image_header_t)+sizeof(esp_image_segment_header_t),4);
  if(h.magic!=ESP_IMAGE_HEADER_MAGIC||h.chip_id!=ESP_CHIP_ID_ESP32S3||!h.hash_appended||
       h.segment_count==0||h.segment_count>ESP_IMAGE_MAX_SEGMENTS||desc!=ESP_APP_DESC_MAGIC_WORD)
   return fail(error,"No es firmware.bin de aplicacion ESP32-S3. No use imagen factory");
  if(!storeBytes(header,sizeof(header),error))return false;
  headerOK=true;
 }
 received+=size;receivedPublic=received;espFirmwareBytesWritten=received;espFirmwareUpdateProgress=received*100/total;
 if(!storeBytes(data,size,error))return false;
 return true;
}
bool finish(Owner who,String &error){
 if(state()!=who||!total){error="No hay carga activa";return false;}
 if(!headerOK||received!=total)return fail(error,"Archivo incompleto");
 if(uploadCache&&!writeCachedImage(error))return false;
 // The sole flash-quiet interval remains held through both validations.
 setPhase(3);if(!opened||!displayMustPark())return fail(error,"Flash OTA no iniciada en modo seguro");
 if(!flushFlashBlock(error))return false;
 if(persisted.load()!=total)return fail(error,"Escritura incompleta");
 free(flashBlock);flashBlock=nullptr;verifyAt=millis();
 esp_err_t e=esp_ota_end(handle);opened=false;
 if(e!=ESP_OK)return fail(error,"Imagen invalida o hash incorrecto: "+String(esp_err_to_name(e)));
 esp_partition_pos_t pos={target->address,target->size};esp_image_metadata_t meta{};
 if(esp_image_verify(ESP_IMAGE_VERIFY,&pos,&meta)!=ESP_OK||meta.image_len!=total)
  return fail(error,"Longitud o integridad de imagen invalida");
 // Only inspect authenticated-by-image-hash segment data; appended bytes cannot supply a board marker.
 // The marker is a compatibility check, NOT a signature authenticating the developer.
 bool found=false;uint8_t buf[1024];
 for(int i=0;i<meta.image.segment_count;i++){
  FwBoardScanner scanner;scanner.reset();
  size_t off=meta.segment_data[i]-target->address,remaining=meta.segments[i].data_len;
  if(off>total||remaining>total-off)return fail(error,"Segmento fuera de imagen");
  while(remaining){
   size_t n=std::min(remaining,sizeof(buf));
   if(esp_partition_read(target,off,buf,n)!=ESP_OK)return fail(error,"Fallo lectura de verificacion");
   scanner.feed(buf,n);off+=n;remaining-=n;
#ifdef ESP_PLATFORM
   if((remaining/1024)%64==0)vTaskDelay(1);
#endif
   if(scanner.hasConflict())return fail(error,"Identificadores de placa contradictorios");
  }
  if(scanner.foundBoard().length()){
    if(fwBoardCheckResult(scanner).length())return fail(error,"Firmware de otra placa: "+scanner.foundBoard());
    found=true;
  }
  taskYIELD();
 }
 if(!found)return fail(error,"Falta identificador exclusivo MMDVM-BOARD: waveshare-4b");
 espFirmwareUpdateActive=false;espFirmwareReadyToFlash=true;firmwareReadyMessageActive=true;espFirmwareUpdateProgress=100;
 owner.store(who==Web?StagedWeb:StagedArduino);setPhase(4);releaseDisplay();
 addLogMessage("[W4B OTA] Imagen compatible e integra; arranque no modificado");
 addLogMessage("[W4B OTA] ms antes de flash="+String(uint32_t(flashAt-startedAt))+" escritura="+String(uint32_t(verifyAt-flashAt))+" verificacion="+String(uint32_t(millis()-verifyAt))+" total="+String(uint32_t(millis()-startedAt)));
 return true;
}
bool activate(Owner who,String &error){
 int expected=who==Web?StagedWeb:StagedArduino;
 if(state()!=expected){error="No hay firmware validado pendiente";return false;}
 if(dmrCallOnAir()){error="Radio activa. Espere fin de llamada";return false;}
 if(!owner.compare_exchange_strong(expected,Rebooting)){error="Estado OTA cambio";return false;}
 setPhase(5);
#ifdef ESP_PLATFORM
 vTaskDelay(pdMS_TO_TICKS(1200)); // visible restart notice before writing boot metadata
#endif
 if(!quietDisplay())return fail(error,"LCD/audio no llego a modo seguro OTA");
 esp_err_t e=esp_ota_set_boot_partition(target);
 if(e!=ESP_OK)return fail(error,"No se pudo seleccionar arranque: "+String(esp_err_to_name(e)));
 espFirmwareReadyToFlash=false;firmwareReadyMessageActive=false;releaseDisplay();return true;
}
// Manual recovery validates the inactive app, including the registered hardware marker.
bool selectPrevious(String &error){
 int expected=Idle;if(!owner.compare_exchange_strong(expected,Rebooting)){error="OTA ocupada";return false;}
 if(dmrCallOnAir())return fail(error,"Radio activa");
 setPhase(3);const auto*r=esp_ota_get_running_partition();target=esp_ota_get_next_update_partition(nullptr);
 if(!fixedPartition(r)||!fixedPartition(target)||r->address==target->address)return fail(error,"Particiones invalidas");
 if(!quietDisplay())return fail(error,"LCD/audio no llego a modo seguro OTA");
 esp_partition_pos_t pos{};pos.offset=target->address;pos.size=target->size;esp_image_metadata_t meta{};
 esp_image_header_t h{};if(esp_partition_read(target,0,&h,sizeof(h))!=ESP_OK||h.magic!=ESP_IMAGE_HEADER_MAGIC||h.chip_id!=ESP_CHIP_ID_ESP32S3||!h.hash_appended||esp_image_verify(ESP_IMAGE_VERIFY,&pos,&meta)!=ESP_OK||meta.image_len>target->size)return fail(error,"No hay imagen anterior integra");
 bool found=false;uint8_t buf[1024]; 
 for(int i=0;i<meta.image.segment_count;i++){FwBoardScanner scanner;scanner.reset();size_t off=meta.segment_data[i]-target->address,remaining=meta.segments[i].data_len;if(off>meta.image_len||remaining>meta.image_len-off)return fail(error,"Segmento invalido");
  while(remaining){size_t n=std::min(remaining,sizeof(buf));if(esp_partition_read(target,off,buf,n)!=ESP_OK)return fail(error,"Lectura fallida");scanner.feed(buf,n);off+=n;remaining-=n;if(scanner.hasConflict())return fail(error,"Identificador contradictorio");}
  if(scanner.foundBoard().length()){if(fwBoardCheckResult(scanner).length())return fail(error,"Placa no compatible");found=true;}taskYIELD();
 }
 if(!found||dmrCallOnAir())return fail(error,"Sin marcador Waveshare o llamada activa");
 if(!quietDisplay())return fail(error,"LCD/audio no llego a modo seguro OTA");
 setPhase(5);if(esp_ota_set_boot_partition(target)!=ESP_OK)return fail(error,"No se pudo seleccionar particion");
 return true;
}
bool confirmRunning(String &error){
#ifdef CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
 auto boot=bootStatus();
 if(boot.allowed)return true;
 if(!boot.pending||!boot.canConfirm){error="Arranque no listo: "+String(boot.imageState)+". Espere 60 s, LCD listo y radio en reposo.";return false;}
 int expected=Idle;
 if(!owner.compare_exchange_strong(expected,Confirming)){error="OTA ocupada";return false;}
 setPhase(6);
#ifdef ESP_PLATFORM
 vTaskDelay(pdMS_TO_TICKS(1200));
#endif
 // OTA metadata is flash too. Use the same RGB/audio quiet handshake as image writes.
 if(!quietDisplay())return fail(error,"Confirmacion: LCD/audio no llego a modo seguro");
 boot=bootStatus();
 if(!boot.pending||!radioIdle())return fail(error,"Confirmacion: cambio de estado o radio activa");
 esp_err_t mark=esp_ota_mark_app_valid_cancel_rollback();
 confirmError.store(mark);
 auto after=bootStatus();
 if(mark!=ESP_OK||!after.allowed||strcmp(after.imageState,"VALID")!=0)
  return fail(error,"Confirmacion pendiente: "+String(esp_err_to_name(mark))+" / "+String(after.imageState));
 addLogMessage("[W4B OTA] Arranque estable 60 s, particion "+String(after.running)+" VALID");
 clear();return true;
#else
 if(bootStatus().allowed)return true;
 error="Estado de arranque incompatible";return false;
#endif
}
void validateRunningAfterBoot(){
#ifdef CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
 static uint32_t last=0;static bool confirmed=false;
 if(confirmed||state()!=Idle||millis()<BOOT_PROBATION||millis()-last<10000)return;
 last=millis();auto s=bootStatus();
 if(s.allowed){confirmed=true;return;}
 if(s.pending&&s.canConfirm){String error;confirmed=confirmRunning(error);}
#endif
}
bool experimentalTestReady(){
#ifdef CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
 if(millis()<120000)return false;
 esp_ota_img_states_t status=ESP_OTA_IMG_UNDEFINED;
 const auto result=esp_ota_get_state_partition(esp_ota_get_running_partition(),&status);
 // ESP_ERR_NOT_FOUND is normal for an initial wired flash without OTA metadata.
 return result==ESP_ERR_NOT_FOUND||(result==ESP_OK&&(status==ESP_OTA_IMG_VALID||status==ESP_OTA_IMG_UNDEFINED));
#else
 return millis()>=120000;
#endif
}
bool cancel(Owner who){
 int s=state();
 if(s==who||s==(who==Web?StagedWeb:StagedArduino)){clear();return true;}
 return false;
}
void loadNativeSettings(){
 nvs_handle_t h;uint8_t enabled=0;char pass[65]={};size_t len=sizeof(pass);
 if(nvs_open("mmdvm",NVS_READONLY,&h)==ESP_OK){
  nvs_get_u8(h,"w4b_ota_en",&enabled);nvs_get_str(h,"w4b_ota_pw",pass,&len);nvs_close(h);
 }
 arduinoOtaPassword=String(pass);configured.store(arduinoOtaPassword.length()>=12);
 arduinoOtaEnabled=enabled&&configured.load();
}
bool nativeConfigured(){return configured.load();}
bool storeNativeSettings(bool enabled,const String &password){
 if(state()!=Idle)return false;
 if(enabled&&password.length()<12&&!configured.load())return false;
 if(password.length()&&(password.length()<12||password.length()>64))return false;
 nvs_handle_t h;if(nvs_open("mmdvm",NVS_READWRITE,&h)!=ESP_OK)return false;
 esp_err_t e=ESP_OK;
 if(password.length())e=nvs_set_str(h,"w4b_ota_pw",password.c_str());
 if(e==ESP_OK)e=nvs_set_u8(h,"w4b_ota_en",enabled);
 if(e==ESP_OK)e=nvs_commit(h);nvs_close(h);return e==ESP_OK;
}
}
