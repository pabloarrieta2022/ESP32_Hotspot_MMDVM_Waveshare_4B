#include "src/display/w4b_terminal.h"
#include "src/display/w4b_live_history.h"
#include "src/display/w4b_touch_directory.h"
#include "src/display/w4b_touch_admin.h"
#include "src/display/w4b_rf_entry.h"
// Waveshare 4B Lite: direct rendering into the single hardware RGB framebuffer.
// Original hotspot by PD2EMC and PD8JO; see LICENSE.
#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <Arduino_GFX_Library.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <atomic>
#include <cmath>
#include <new>
#include <time.h>
#include "src/display/w4b_ui_settings.h"
#include "src/display/w4b_keyboard.h"
#include "src/display/w4b_desktop.h"
#include "src/system/system_ntp.h"
#include "src/display/w4b_local_hw.h"
#include "src/display/w4b_power.h"
#include "src/services/w4b_messages.h"
#include "src/display/w4b_weather.h"
#include "src/display/waveshare_globe.h"
#include "src/display/w4b_ui_assets.h"
#include "src/display/w4b_branding.h"
#include "src/display/qr/qrcodegen.h"
#include "src/display/w4b_profiles.h"
#include "src/mmdvm/mmdvm_mode_logic.h"
#include "src/mmdvm/mmdvm_ysf.h"
#include "src/mmdvm/mmdvm_dstar.h"
#include "src/mmdvm/mmdvm_m17.h"
#include "src/mmdvm/mmdvm_p25.h"
#include "src/mmdvm/mmdvm_nxdn.h"
#include "src/mmdvm/mmdvm_ysf2dmr.h"
#include "src/mmdvm/mmdvm_nxdn2dmr.h"
#include "src/mmdvm/mmdvm_dmr2ysf.h"
#include "src/mmdvm/mmdvm_dmr2nxdn.h"
#include "src/display/w4b_country_es.h"
#include "src/display/flags_data.h"
#include "src/display/w4b_ar_atlas.h"
#include "src/system/callsign_country.h"
#include "src/system/system_worldmap.h"
#include "src/display/waveshare_display.h"
#include "src/display/waveshare_pins.h"
#include "src/system/system_wifi.h"
#include "src/system/system_activity.h"
#include "src/system/system_logger.h"
#include "src/system/system_modem.h"
#include "src/system/w4b_ota.h"
#include "src/system/w4b_health.h"
#include "src/mmdvm/mmdvm_mode.h"
#include "src/mmdvm/mmdvm_dmr.h"
extern String userCallsign,firmwareVersion,modemFirmwareVersion,wifiApSsid,wifiApPassword,dmrServer;
extern uint32_t userDmrId,dmrRxFreq,dmrTxFreq;
extern int32_t mmdvmRxOffset,mmdvmTxOffset;
extern uint16_t webServerPort;
extern volatile bool dmrLoggedIn;
extern volatile int espFirmwareUpdateProgress;
extern uint32_t factoryResetMarker;
extern const uint32_t FACTORY_RESET_MAGIC;
static std::atomic<uint32_t> screenTransitions{0};
static std::atomic<uint8_t> screenRequested{W4BScreen::ATLAS},screenActive{0};
W4BScreen::Status waveshareScreenStatus(){return {screenTransitions.load(),screenRequested.load(),screenActive.load()};}
static std::atomic<bool> lcdRepair{false},displayReady{false},lcdWorker{false};
bool waveshareDisplayReady(){return displayReady.load();}
static std::atomic<uint32_t> otaQuietRequest{0},otaQuietAck{0};
bool waveshareWaitForOtaQuiet(){
 if(!lcdWorker.load())return true; // only a genuinely absent LCD worker may bypass
 const uint32_t seq=otaQuietRequest.fetch_add(1)+1,started=millis();
 while(otaQuietAck.load()!=seq&&millis()-started<3000)vTaskDelay(pdMS_TO_TICKS(10));
 return otaQuietAck.load()==seq||!lcdWorker.load();
}
void requestWaveshareLcdRepair(){lcdRepair.store(true);}
static std::atomic<uint8_t> lcdRequested{0},lcdMHz{6},lcdBaseline{6},lcdStatus{0},lcdBounce{0};
static std::atomic<uint32_t> lcdDeadline{0},lcdRepairs{0},lcdMeasuredKHz{0};
static std::atomic<bool> lcdConfirm{false};
bool waveshareCanRestart(){return !W4BUI::radioBusy()&&W4BOta::state()==W4BOta::Idle;}
bool restartRfNow(){if(!waveshareCanRestart())return false;delay(180);if(!waveshareCanRestart())return false;ESP.restart();return true;}
bool requestWaveshareLcdClock(uint8_t mhz){
 if(mhz<6||mhz>8||!waveshareDisplayReady()||!W4BUI::flag(W4BUI::DEVELOPER)||!waveshareCanRestart())return false;
 lcdRequested.store(mhz);lcdStatus.store(7);return true;
}
bool confirmWaveshareLcdClock(){if(!W4BUI::flag(W4BUI::DEVELOPER)||!waveshareCanRestart()||!lcdDeadline.load())return false;lcdConfirm.store(true);return true;}
uint8_t waveshareLcdClockMHz(){return lcdMHz.load();}
uint32_t waveshareLcdMeasuredKHz(){return lcdMeasuredKHz.load();}
uint8_t waveshareLcdBounceLines(){return lcdBounce.load();}
uint32_t waveshareLcdRepairs(){return lcdRepairs.load();}
uint32_t waveshareLcdTrialSeconds(){uint32_t d=lcdDeadline.load();int32_t left=int32_t(d-millis());return d&&left>0?(left+999)/1000:0;}
const char* waveshareLcdStatus(){switch(lcdStatus.load()){case 1:return "Prueba temporal: confirmar";case 2:return "Guardado para el arranque";case 3:return "Reloj anterior restaurado";case 4:return "Error del controlador";case 5:return "LCD resincronizado";case 6:return "Ocupado: espere reposo";case 7:return "Pendiente de aplicar";case 8:return "Esperando VSYNC / medicion";case 9:return "Fallo al guardar";default:return "Frecuencia de arranque";}}
namespace {
using namespace W4B;
Arduino_XCA9554SWSPI *io=nullptr;
Arduino_ESP32RGBPanel *rgb=nullptr;
Arduino_RGB_Display *panel=nullptr;
uint8_t touchAddress=0;bool touchedBefore=false;uint32_t touchAt=0;
uint16_t BG=RGB565(8,19,35),CARD=RGB565(17,34,54),CARD2=RGB565(26,48,69),INK=RGB565(239,247,255),
 MUTED=RGB565(152,177,199),CYAN=RGB565(62,213,237),GREEN=RGB565(81,221,170),AMBER=RGB565(255,197,75),RED=RGB565(250,119,104),LINE=RGB565(42,70,96);
enum Page:uint8_t{RADIO,SYSTEM,WIFI,SCAN,PASSWORD,CONNECTING,RESET_CONFIRM,OTA,MODULES,OPTIONS,CITIES,DIAG,WORLD,CLOCK_VIEW,ABOUT,ACTIVITY,ADVANCED,QR_VIEW,PROFILES,DESKTOP_MENU,AUDIO_CFG,KEYS_CFG,APPEAR,CLIMATE_CFG,DEV_MENU,DBG_MODULES,DBG_TRACE,HW_TEST,NOTICES,UTILS,NIGHT_CFG,LCD_LAB,MODE_SELECT,GEO_CFG,COUNTRIES,MESSAGES,MSG_CFG,MSG_COMPOSE,MSG_EDIT,MSG_DETAIL,MSG_BROKER,MSG_CLEAR,ADMIN_HOME,ADMIN_LANG,ADMIN_GROUP,ADMIN_SECTION,ADMIN_FORM,ADMIN_EDIT,ADMIN_CONFIRM,ADMIN_WEB,ADMIN_DIR,ADMIN_QUERY,TERMINAL,LIVE_STATUS,LIVE_NETWORK,LIVE_RADIO,LIVE_MODEM,STYLE_PICK,MAP_TEST,POWER_CFG,TERMINAL_CFG};
Page page=WORLD;
Page powerReturn=WORLD;W4BPower::Calibration powerDraft;
bool livePage(Page p){return p>=LIVE_STATUS&&p<=LIVE_MODEM;}
void liveRelease();
bool liveAllocated();
namespace TouchAdmin { void transition(Page,Page); bool isPage(Page); bool inNativeMenu(); void draw(); bool tap(int,int); void poll(); void quickFrequency(Page); void quickReflector(Page); }
uint8_t msgPage=0,msgField=0;char msgTo[17]{},msgBody[121]{},msgEdit[121]{};uint8_t msgLen=0,msgMax=0;Page msgEditBack=MSG_COMPOSE;W4BMsg::Entry msgSelected{};W4BMsg::Broker msgBroker{};bool brokerPending=false,brokerValid=false;uint32_t msgStamp=0,msgIncoming=0;bool full=true,dirty=false;uint8_t scrollPage=0,keyMode=0;
bool showPassword=false,secure=true;
char selectedSsid[33]={},password[65]={},message[70]={};
uint8_t passLen=0;LocalWifiNetwork* networks=nullptr;int netCount=0;
uint32_t lastMetrics=0;char lastStatus[240]={};
LocalScanState lastScan=SCAN_IDLE;
W4BGlobe::Globe* globe=nullptr;uint32_t lastGlobeAttempt=0,lastFrame=0,lastActivity=0,callStart=0,lastCallPoll=0;
bool liveCall=false,located=false,worldSpin=false,worldInfoDirty=false,manualSpin=false,manualHome=false,homeNow=true;uint32_t manualPanAt=0;char worldIso[3]={};int demo=-1;bool autoClock=false;uint32_t globeStateStamp=0;uint8_t cityPage=0;uint32_t optionsStamp=0,serviceStamp=0,clockStamp=0;
char worldCall[40]={},worldCountry[65]={},worldKey[256]={},worldName[48]={},worldState[48]={},worldDest[40]={};uint32_t worldTG=0;bool worldNetwork=false;
uint8_t worldMode=MMDVM_MODE_DMR,displayRot=0,profileSelected=255;int aboutPos=0,aboutTouchY=0,aboutTouchPos=0;bool aboutDragging=false;uint32_t aboutFrameAt=0,restartDeadline=0;bool apShown=false,backlightOff=false;
uint32_t keyAt[2]={},keyStart[2]={},keyLastRelease[2]={},keyPoll=0;bool keyPrev[2]={},keyPressed[2]={};bool keyMuted=false;uint32_t keyPending[2]={};uint8_t selectedKey=0;Page beforeCall=WORLD,noticeReturn=WORLD,cityReturn=OPTIONS;bool autoCallPage=false;
 uint8_t paletteStamp=255,pattern=0;int testX=-1,testY=-1;bool dimmed=false;uint32_t nightPoll=0,noticeStamp=0;
 uint8_t dailyBits[32]{};uint16_t dailyCount=0,dailyDate=0,countryPage=0;
 uint32_t lastRadioSeen=0,globePaintAt=0,geoStamp=0;
 constexpr unsigned COUNTRY_COUNT=sizeof(W4B_COUNTRY_ES)/sizeof(W4B_COUNTRY_ES[0]);
 const char* countryLabel(const char*iso){for(auto&e:W4B_COUNTRY_ES)if(!strcmp(e.iso,iso))return e.name;return iso;}
 void recordCountry(const char*iso){if(!iso)return;for(unsigned i=0;i<COUNTRY_COUNT&&i<256;i++)if(!strcmp(iso,W4B_COUNTRY_ES[i].iso)){if(!(dailyBits[i/8]&(1u<<(i%8)))){dailyBits[i/8]|=1u<<(i%8);dailyCount++;}break;}}
 void reloadRecent(){if(!globe)return;globe->clearRecent();for(unsigned i=0;i<COUNTRY_COUNT&&i<256;i++)if(dailyBits[i/8]&(1u<<(i%8))){float la,lo;if(findCountryLatLon(W4B_COUNTRY_ES[i].iso,la,lo))globe->recent(la,lo);}}
 bool orbitalClock(){return page==CLOCK_VIEW&&(W4BUI::desktop().clock==2||W4BUI::desktop().clock==4);}
 uint8_t effectiveStyle(){return W4BUI::STYLE_SOLAR;}
 W4BUI::GlobeTap mapTap(int x,int y){
  if(effectiveStyle()!=W4BUI::STYLE_SOLAR)return W4BUI::globeTap(x,y);
  if(x<16||x>=464||y<98||y>=322)return W4BUI::TAP_NONE;
  if(x<166)return W4BUI::TAP_LEFT;if(x>=314)return W4BUI::TAP_RIGHT;return W4BUI::TAP_HOME;
 }
 uint16_t protocolColor(uint8_t m){if(!W4BUI::geoOptions().protocolColor)return CYAN;switch(m){case MMDVM_MODE_DMR:return GREEN;case MMDVM_MODE_YSF:return CYAN;case MMDVM_MODE_NXDN:return 0xFB4C;case MMDVM_MODE_DSTAR:return AMBER;case MMDVM_MODE_M17:return 0xC33F;default:return AMBER;}}

 bool gesturePending=false;int gestureX=0,gestureY=0;Page gesturePage=WORLD;
 void brightness(){bool night=W4BUI::nightNow();if(night&&!dimmed){if(ledcAttach(BL,5000,8))dimmed=true;}else if(!night&&dimmed){ledcDetach(BL);dimmed=false;pinMode(BL,OUTPUT);}if(dimmed)ledcWrite(BL,backlightOff?255:165);else digitalWrite(BL,backlightOff?BL_OFF:BL_ON);}
 void theme(uint8_t p){ if(p==0){BG=RGB565(8,19,35);CARD=RGB565(17,34,54);CARD2=RGB565(26,48,69);CYAN=RGB565(62,213,237);INK=RGB565(239,247,255);MUTED=RGB565(152,177,199);LINE=RGB565(42,70,96);}
 else if(p==1){BG=RGB565(12,23,17);CARD=RGB565(25,42,31);CARD2=RGB565(35,58,42);CYAN=RGB565(160,232,124);INK=RGB565(231,245,226);MUTED=RGB565(142,171,141);LINE=RGB565(53,86,55);}
 else{BG=RGB565(26,13,14);CARD=RGB565(46,27,25);CARD2=RGB565(64,36,32);CYAN=RGB565(245,151,85);INK=RGB565(255,229,205);MUTED=RGB565(196,153,132);LINE=RGB565(89,55,44);}}
 
void setBacklight(bool off){backlightOff=off;brightness();W4BUI::setForeground(off?W4BUI::VIEW_MENU:page==WORLD?W4BUI::VIEW_WORLD:page==CLOCK_VIEW?W4BUI::VIEW_CLOCK:page==OTA?W4BUI::VIEW_OTA:W4BUI::VIEW_MENU);}
void bitmap(int x,int y,const uint16_t*data,int w,int h){panel->draw16bitRGBBitmap(x,y,const_cast<uint16_t*>(data),w,h);}


bool probe(uint8_t a) {
  Wire.beginTransmission(a);
  return Wire.endTransmission() == 0;
}
bool readReg(uint8_t a, uint16_t reg, uint8_t *data, uint8_t size) {
  Wire.beginTransmission(a);
  Wire.write(uint8_t(reg >> 8)); Wire.write(uint8_t(reg));
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(a, size) != size) return false;
  for (uint8_t i=0; i<size; ++i) data[i] = Wire.read();
  return true;
}
void clearTouch() {
  Wire.beginTransmission(touchAddress);
  Wire.write(uint8_t(0x81)); Wire.write(uint8_t(0x4e)); Wire.write(uint8_t(0));
  Wire.endTransmission();
}
// The GT911 interrupt is used only for address selection; then released as input.
void initTouch() {
  io->pinMode(TOUCH_INT, OUTPUT); io->digitalWrite(TOUCH_INT, LOW);
  io->pinMode(TOUCH_RST, OUTPUT); io->digitalWrite(TOUCH_RST, LOW);
  delay(20); io->digitalWrite(TOUCH_RST, HIGH); delay(100);
  io->pinMode(TOUCH_INT, INPUT); delay(100);
  for (uint8_t a : {uint8_t(0x5D), uint8_t(0x14)}) {
    uint8_t id[4] = {};
    if (probe(a) && readReg(a, 0x8140, id, 4)) {
      touchAddress = a;
      addLogMessage("[W4B] GT911 responded at 0x" + String(a, HEX));
      clearTouch();
      return;
    }
  }
  addLogMessage("[W4B] GT911 not detected; status screen only");
}
int readTouch(int &x, int &y) {
  if (!touchAddress) return -1;
  uint8_t status = 0;
  if (!readReg(touchAddress, 0x814e, &status, 1) || !(status & 0x80)) return -1;
  bool down = (status & 0x0f) > 0;
  uint8_t p[5] = {};
  bool valid = down && readReg(touchAddress, 0x814f, p, sizeof(p));
  clearTouch();
  if (!down) return 0;
  if (!valid) return -1;
  x = p[1] | (p[2] << 8); y = p[3] | (p[4] << 8);
 int px=x,py=y;if(displayRot==1){x=py;y=479-px;}else if(displayRot==2){x=479-px;y=479-py;}else if(displayRot==3){x=479-py;y=px;}
  return (x < WIDTH && y < HEIGHT) ? 1 : -1;
}

// Proportional fonts and palette from v0.3, directly in the RGB framebuffer.
const GFXfont* chooseFont(int scale,bool bold=false){
 if(scale>=5)return &FreeSansBold24pt7b;
 if(scale>=3)return &FreeSansBold18pt7b;
 if(scale==2)return bold?&FreeSansBold12pt7b:&FreeSans12pt7b;
 return bold?&FreeSansBold9pt7b:&FreeSans9pt7b;
}
void label(int x,int y,int width,const char*s,uint16_t color,int scale,bool center=false,bool bold=false){
 char buf[150];size_t n=0;
 for(size_t i=0;s[i]&&n<sizeof(buf)-1;i++){unsigned char c=s[i];if(c>=32&&c<127)buf[n++]=c;else if((c&0xc0)!=0x80)buf[n++]='?';}
 buf[n]=0;panel->setFont(chooseFont(scale,bold));panel->setTextSize(scale>=8?2:1);panel->setTextColor(color);
 int16_t bx=0,by=0;uint16_t w=0,h=0;
 panel->getTextBounds(buf,0,0,&bx,&by,&w,&h);
 while(n&&w>width){buf[--n]=0;panel->getTextBounds(buf,0,0,&bx,&by,&w,&h);}
 panel->setCursor(x+(center?(width-int(w))/2:0)-bx,y-by);
 panel->print(buf);
}
void text(int x,int y,const char*s,uint16_t color=INK,int scale=2,int maxWidth=450){label(x,y,std::min(maxWidth,480-x),s,color,scale);}
void centered(int y,const char*s,uint16_t c=INK,int scale=2){label(12,y,456,s,c,scale,true,true);}
#include "src/display/w4b_legacy_i18n.inc"
void button(int x,int y,int w,int h,const char*labelText,bool active=false,uint16_t fill=CARD,int scale=2){
 labelText=localCaption(labelText);
 uint16_t bg=active?CYAN:fill==CARD?CARD2:fill;panel->fillRoundRect(x,y,w,h,10,bg);
 int fs=(scale==1||w<120||h<38)?1:2;
 // Long labels fit the proportional 9pt font, never overflow a button.
 if(strlen(labelText)*8u>(unsigned)(w-12))fs=1;
 if(!active&&w>=145&&h>=38)panel->fillRoundRect(x+6,y+7,3,h-14,1,CYAN);
 label(x+8,y+(h-(fs==1?13:19))/2,w-16,labelText,active?BG:INK,fs,true,true);
}
void menuCard(int x,int y,int w,int h,uint16_t accent=CYAN,uint16_t fill=CARD){
 panel->fillRoundRect(x,y,w,h,9,fill);panel->fillRoundRect(x+5,y+7,3,std::max(4,h-14),1,accent);
}
// Every normal page, including native administration, uses the same status strip.
void worldPower(bool force=false);
void header(const char* title){panel->fillScreen(BG);panel->fillRoundRect(8,5,464,42,9,CARD);panel->fillRoundRect(15,13,4,26,2,CYAN);label(26,12,(page==WORLD||page==TERMINAL)?170:302,localCaption(title),INK,2,false,true);panel->drawFastHLine(15,49,450,LINE);worldPower(true);}
void tag(int x,int y,int w,const char*s,uint16_t c){panel->fillRoundRect(x,y,w,26,9,CARD2);label(x+4,y+6,w-8,s,c,1,true,true);}
void bottom(){
 panel->fillRect(0,430,480,50,BG);panel->drawFastHLine(0,430,480,LINE);
 const char*names[]={W4BAdmin::tr({"MUNDO","WORLD","WELT"}),"RADIO",W4BAdmin::tr({"RED","NETWORK","NETZ"}),W4BAdmin::tr({"MENU","MENU","MENUE"})};const Page pages[]={WORLD,RADIO,WIFI,ADMIN_HOME};
 for(int i=0;i<4;i++){int x=4+i*119;bool on=page==pages[i];
  if(on){panel->fillRoundRect(x,437,114,36,9,CARD2);panel->fillRoundRect(x+42,471,30,3,1,CYAN);}
  label(x,444,114,names[i],on?CYAN:MUTED,1,true,true);
 }
}
void back(){button(10,430,460,42,W4BAdmin::tr({"VOLVER","BACK","ZURUECK"}));}
bool terminalTouch=false;
// Resource ownership is defined by the destination page group, not by the navigation path.
uint8_t screenMask(Page p){
 if(p==WORLD)return W4BScreen::requested(W4BScreen::WORLD);
 if(p==CLOCK_VIEW){auto c=W4BUI::desktop().clock;return W4BScreen::requested(W4BScreen::CLOCK,c==2||c==4);}
 if(livePage(p))return W4BScreen::requested(W4BScreen::STATUS);
 if(p==SCAN)return W4BScreen::requested(W4BScreen::WIFI_SCAN);
 if(p==TERMINAL)return W4BScreen::requested(W4BScreen::LOCAL_RADIO);
 if(p==ADMIN_FORM||p==ADMIN_EDIT||p==ADMIN_CONFIRM||p==ADMIN_DIR||p==ADMIN_QUERY)return W4BScreen::requested(W4BScreen::ADMIN_EDIT);
 return 0;
}
void go(Page p){
 if(p==SYSTEM||p==DESKTOP_MENU)p=ADMIN_HOME; // one menu root, including legacy routes
 if(page==TERMINAL&&p!=TERMINAL){W4BTerminal::cancel();W4BTerminal::press(false);W4BUI::cancelMicTest();terminalTouch=false;}
 uint8_t want=screenMask(p);
 if(!(want&W4BScreen::SCAN)&&networks){free(networks);networks=nullptr;netCount=0;}
 if(page!=p)TouchAdmin::transition(page,p);
 if(!(want&W4BScreen::HISTORY))liveRelease();
 if(page==WORLD&&p!=WORLD)demo=-1;
 if(page!=p){manualPanAt=0;if(page==MSG_EDIT&&p!=msgEditBack)memset(msgEdit,0,sizeof(msgEdit));if(page==MSG_BROKER&&p!=MSG_EDIT)memset(&msgBroker,0,sizeof(msgBroker));}
 if(page==p){full=true;return;}
 if(globe&&!(want&W4BScreen::ATLAS)){globe->~Globe();free(globe);globe=nullptr;worldKey[0]=0;W4BUI::setState(W4BUI::GLOBE,W4BUI::SUSPENDED);}
 gesturePending=false;aboutDragging=false;restartDeadline=0;page=p;screenRequested=want;screenTransitions.fetch_add(1);W4BTerminal::setFocus(p==TERMINAL);if(p==MODULES)message[0]=0;if(p==ABOUT){aboutPos=0;aboutFrameAt=millis();}if(p==PROFILES)profileSelected=255;W4BUI::setForeground(p==WORLD?W4BUI::VIEW_WORLD:p==CLOCK_VIEW?W4BUI::VIEW_CLOCK:p==OTA?W4BUI::VIEW_OTA:W4BUI::VIEW_MENU);
 full=true;lastStatus[0]=0;
 if(p==WORLD||p==CLOCK_VIEW){worldKey[0]=0;lastGlobeAttempt=0;lastFrame=0;}
}
void nav(int x){if(x<120)go(WORLD);else if(x<240)go(RADIO);else if(x<360){message[0]=0;go(WIFI);}else go(ADMIN_HOME);}
void msg(const char*s){strlcpy(message,s,sizeof(message));}
void erasePassword(){volatile char *p=password;for(unsigned i=0;i<sizeof(password);i++)p[i]=0;passLen=0;showPassword=false;}
void tile(int x,int y,int w,int h,const char*caption,const char*val,uint16_t color=INK){
 panel->fillRoundRect(x,y,w,h,14,CARD);text(x+13,y+10,caption,MUTED,1,w-26);text(x+13,y+h-31,val,color,2,w-26);
}
bool linkedNow(){switch(mmdvmActiveMode){case MMDVM_MODE_YSF:case MMDVM_MODE_DMR2YSF:case MMDVM_MODE_NXDN2YSF:case MMDVM_MODE_P252YSF:return ysfLinked();case MMDVM_MODE_DSTAR:return dstarLinked();case MMDVM_MODE_M17:return m17Linked();case MMDVM_MODE_P25:case MMDVM_MODE_YSF2P25:return p25Link.linked();case MMDVM_MODE_NXDN:case MMDVM_MODE_DMR2NXDN:case MMDVM_MODE_YSF2NXDN:return nxdnLink.linked();case MMDVM_MODE_YSF2DMR:return dmrLoggedIn&&ysf2dmrTg;case MMDVM_MODE_NXDN2DMR:return dmrLoggedIn&&nxdn2dmrTg;case MMDVM_MODE_DMR:return dmrLoggedIn;default:return false;}}
const char* rfState(){return !mmdvmReady?"Inicializando":!modemPresent?"Sin modem":dmrTxActive?"TX RF":dmrRfRxActive?"RX RF":"En escucha";}
void drawRadio(){
 header("Radio");bottom();
 char b[90];snprintf(b,sizeof(b),"%s  /  %lu",userCallsign.c_str(),(unsigned long)userDmrId);text(16,51,b,MUTED,2,448);
 W4BRfEntry::formatMHz(dmrRxFreq,b,sizeof b);tile(12,293,224,70,W4BAdmin::tr({"RX MHz / AJUSTAR","RX MHz / EDIT","RX MHz / AENDERN"}),b,CYAN);
 W4BRfEntry::formatMHz(dmrTxFreq,b,sizeof b);tile(244,293,224,70,W4BAdmin::tr({"TX MHz / AJUSTAR","TX MHz / EDIT","TX MHz / AENDERN"}),b,CYAN);
}
bool drawCountryFlag(const char*iso,int x,int y){
 if(W4BUI::flag(W4BUI::HIDE_FLAGS)||!iso||!iso[0])return false;
 for(const auto &f:FLAG_INDEX){if(f.iso[0]!=iso[0]||f.iso[1]!=iso[1])continue;
  int pos=0;for(uint32_t i=f.offset;i+2<f.offset+f.length&&i+2<sizeof(FLAG_DATA)&&pos<FLAG_W*FLAG_H;i+=3){
   int run=FLAG_DATA[i];uint16_t color=FLAG_DATA[i+1]|(uint16_t(FLAG_DATA[i+2])<<8);
   while(run&&pos<FLAG_W*FLAG_H){int col=pos%FLAG_W,row=pos/FLAG_W,n=std::min(run,FLAG_W-col);
    panel->drawFastHLine(x+col,y+row,n,color);pos+=n;run-=n;}
  }return true;
 }return false;
}
void radioStatus(){
 auto c=getDmrCallInfo();auto h=getDmrLastHeard();
 bool live=c.active&&(int32_t)(c.displayUntil-millis())>0;bool valid=live||h.valid;
 String call=live?(c.callsign.length()?c.callsign:c.id):(h.valid?(h.callsign.length()?h.callsign:h.id):"MMDVM");
 String name=live?c.name:(h.valid?h.name:"");String country=live?c.country:(h.valid?h.country:"");
 uint32_t tg=live?c.talkgroup:h.talkgroup;char b[240];
 snprintf(b,sizeof(b),"%s|%s|%s|%d|%lu|%d|%s|%lu|%d|%u",call.c_str(),name.c_str(),country.c_str(),live,(unsigned long)tg,linkedNow(),rfState(),live?(unsigned long)((millis()-c.startMillis)/1000):h.durationSec,h.berX10,mmdvmActiveMode);
 if(!strcmp(b,lastStatus))return;strlcpy(lastStatus,b,sizeof(lastStatus));dirty=true;
 panel->fillRoundRect(12,82,456,200,17,CARD);uint16_t color=live?(c.fromNetwork?AMBER:GREEN):CYAN;
 button(24,90,188,30,live?(c.fromNetwork?"RED > RF":"RF > RED"):valid?"ULTIMA LLAMADA":"EN ESCUCHA",live,CARD2,1);char duration[64];uint32_t sec=live?(millis()-c.startMillis)/1000:h.durationSec;snprintf(duration,sizeof(duration),"%02lu:%02lu / SLOT %s",(unsigned long)sec/60,(unsigned long)sec%60,(live?c.slot:h.slot)==1?"1":(live?c.slot:h.slot)==2?"2":"-");label(226,97,225,duration,CYAN,1,true);
 text(24,128,call.c_str(),INK,5,430);text(26,181,name.length()?name.c_str():rfState(),MUTED,2,425);
 String loc=live?c.state:h.state;if(loc.length())loc+=" / ";loc+=country;if(!live&&h.valid&&h.berX10>=0){char ber[28];snprintf(ber,sizeof(ber),"  BER %.1f%%",h.berX10/10.f);loc+=ber;}float fl,fn;const char *flagIso=nullptr;
 if(valid){if(!findCountryLatLon(country,fl,fn,&flagIso))findCountryLatLon(countryFromCallsign(call),fl,fn,&flagIso);}
 bool showFlag=drawCountryFlag(flagIso,426,210);
 text(26,212,loc.length()?loc.c_str():"Esperando actividad de radio",MUTED,1,showFlag?388:425);
 panel->drawFastHLine(26,236,430,LINE);uint8_t mode=live?c.mode:(h.valid?h.mode:mmdvmActiveMode);String dest=live?c.dest:h.dest;if(mode==MMDVM_MODE_DMR)snprintf(b,sizeof(b),"DMR   /   TG %lu",(unsigned long)tg);else snprintf(b,sizeof(b),"%s   /   %s",mmdvmModeName(mode),dest.c_str());text(26,249,valid?b:rfState(),color,2,300);if(valid&&mode==MMDVM_MODE_DMR&&tg)button(344,243,110,33,W4BUI::isFavoriteTg(tg)?"FAV ON":"FAVORITO",W4BUI::isFavoriteTg(tg),CARD2,1);
 panel->fillRoundRect(12,373,456,45,10,CARD2);text(25,378,mmdvmModeName(mmdvmActiveMode),CYAN,1,225);text(25,400,linkedNow()?"ENLACE OK":rfState(),linkedNow()?GREEN:AMBER,1,225);button(276,378,184,35,"CAMBIAR MODO",true,CARD2,1);
}
static const uint8_t SELECT_MODES[]={MMDVM_MODE_DMR,MMDVM_MODE_YSF,MMDVM_MODE_DSTAR,MMDVM_MODE_M17,MMDVM_MODE_NXDN,MMDVM_MODE_P25,MMDVM_MODE_YSF2DMR,MMDVM_MODE_DMR2YSF,MMDVM_MODE_NXDN2DMR,MMDVM_MODE_DMR2NXDN,MMDVM_MODE_YSF2NXDN,MMDVM_MODE_NXDN2YSF,MMDVM_MODE_YSF2P25,MMDVM_MODE_P252YSF};
void drawModeSelect(){
 header("Modos de radio");back();
 char b[85];snprintf(b,sizeof(b),"ACTIVO: %s / %s",mmdvmModeName(mmdvmActiveMode),linkedNow()?"ENLACE OK":"Sin enlace");text(16,56,b,CYAN,1,450);
 for(unsigned i=0;i<sizeof(SELECT_MODES);i++){int y=80+(i/2)*42;
  button(12+(i%2)*232,y,224,38,mmdvmModeName(SELECT_MODES[i]),mmdvmActiveMode==SELECT_MODES[i],i>=6?CARD2:CARD,2);}
 text(16,373,mmdvmModeSwitching()?"Cambiando modo...":"Nuevos Cross Mode: experimentales / ajustar en web.",MUTED,1,450);
 button(12,394,124,30,"RF OFF",mmdvmActiveMode==MMDVM_MODE_NONE,CARD2,1);
 text(148,400,message[0]?message:mmdvmCoreStats.lastSwitchError,AMBER,1,315);
}
void drawSystem(){
 header("Sistema");tag(16,59,450,firmwareVersion.c_str(),CYAN);
 button(12,92,456,48,"PANEL DE CONTROL",true);
 button(12,147,224,48,"SERVICIOS");button(244,147,224,48,"ESCRITORIO",true);
 button(12,202,224,48,"DIAGNOSTICO");button(244,202,224,48,"AJUSTES");
 button(12,257,224,48,"REPARAR LCD");button(244,257,224,48,"RELOJ");
 button(12,312,224,48,"ACTIVIDAD");button(244,312,224,48,"ACERCA DE");
 button(12,367,224,48,"PERFILES");button(244,367,224,48,"RESET FABRICA",false,0x792B);
 bottom();
}
void drawMetrics(){
 dirty=true;char b[120];panel->fillRect(12,53,456,371,BG);
 const size_t cap=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
 auto tr=[](const char*a,const char*b,const char*c){return W4BAdmin::tr({a,b,c});};
 auto card=[&](int y,const char*title,const char*value,uint16_t color){menuCard(12,y,456,51,color);text(28,y+5,title,MUTED,1,430);text(28,y+26,value,color,1,430);};
 snprintf(b,sizeof b,"%u KiB / min %u KiB",(unsigned)(heap_caps_get_free_size(cap)/1024),(unsigned)(heap_caps_get_minimum_free_size(cap)/1024));card(55,tr("RAM interna libre","Free internal RAM","Interner RAM frei"),b,GREEN);
 snprintf(b,sizeof b,"%u KiB / DMA %u KiB",(unsigned)(heap_caps_get_largest_free_block(cap)/1024),(unsigned)(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA)/1024));card(109,tr("Mayor bloque interno","Largest internal block","Groesster interner Block"),b,CYAN);
 snprintf(b,sizeof b,"%u KiB / max block %u KiB",(unsigned)(ESP.getFreePsram()/1024),(unsigned)(heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)/1024));card(163,"PSRAM",b,CYAN);
 auto o=W4BHealth::slots();snprintf(b,sizeof b,"App %d / boot %d | A: %s B: %s",o.running,o.boot,W4BHealth::stateName(o.state[0]),W4BHealth::stateName(o.state[1]));card(217,"OTA",b,(o.running>=0&&o.state[o.running]==1)?AMBER:GREEN);
 auto d=W4BHealth::resetReport();snprintf(b,sizeof b,"%s | %s / F%u | %lu KiB",W4BHealth::reasonName(d.reason),W4BHealth::activityName(d.last.activity),d.last.step,(unsigned long)(d.last.heap/1024));card(271,tr("Ultimo reinicio","Last reset","Letzter Neustart"),b,AMBER);
 snprintf(b,sizeof b,"%s | %s F%u",W4BHealth::reasonName(d.faultReason),W4BHealth::activityName(d.fault.activity),d.fault.step);card(325,tr("Ultimo fallo guardado","Last saved fault","Letzter Fehler"),b,MUTED);
 snprintf(b,sizeof b,"LCD %u MHz / DMA %u filas | RTC %s | /w4b-live",waveshareLcdClockMHz(),waveshareLcdBounceLines(),W4BUI::localRtcValid()?"OK":"--");text(20,389,b,MUTED,1,440);
 auto bat=W4BPower::status();char bu[12];if(bat.percent>=0)snprintf(bu,sizeof bu,"%d%%",bat.percent);else strcpy(bu,"--");snprintf(b,sizeof b,"%s BAT %s | LCD stack min %lu B",bat.fresh&&bat.raw.usb?"USB":"",bu,(unsigned long)W4BHealth::stackMin(W4BHealth::LCD));text(20,408,b,MUTED,1,440);
}
void drawDiag(){header("Diagnostico");back();drawMetrics();}
uint32_t moduleSignature(){uint32_t h=W4BUI::settingStamp();for(unsigned i=0;i<W4BUI::COUNT_MODULES;i++)h=h*33+W4BUI::state(W4BUI::Module(i));auto m=W4BMsg::summary();return h*33+uint32_t(W4BMsg::config().enabled)*4+uint32_t(m.ready)*2+uint32_t(m.connected);}
void drawModules(){
 using namespace W4BUI;header("Servicios");back();auto s=settings();if(message[0])text(240,16,message,AMBER,1,228);
 for(unsigned i=0;i<COUNT_MODULES;i++){
  int y=56+i*40;bool on=enabled(Module(i),s);auto st=state(Module(i));
  menuCard(12,y,456,37);text(22,y+3,moduleNames[i],INK,2,220);text(22,y+22,stateName(st),st==LOW_MEMORY||st==ERROR||st==UNAVAILABLE?AMBER:on?GREEN:MUTED,1,220);
  button(356,y+3,106,30,on?"ON":"OFF",on,CARD,2);
 }
 auto mc=W4BMsg::config();auto ms=W4BMsg::summary();int my=56+COUNT_MODULES*40;panel->fillRoundRect(12,my,456,37,8,CARD);text(22,my+3,"Mensajes",INK,2,220);text(22,my+22,!mc.enabled?"OFF":!ms.ready?"PSRAM baja":ms.connected?"MQTT conectado":"Activo / sin enlace",ms.connected?GREEN:MUTED,1,225);button(356,my+3,106,30,mc.enabled?"ON":"OFF",mc.enabled,CARD,2);
 button(12,385,224,34,"TODO OFF",false,0x792B,2);button(244,385,224,34,"AJUSTES",false,CARD,2);serviceStamp=moduleSignature();
}
void drawOptions(){
 using namespace W4BUI;auto s=settings();header("Ajustes de modulos");back();
 panel->fillRoundRect(12,58,456,48,8,CARD);text(22,74,"Atlas Solar",INK,2);button(274,64,186,36,W4BUI::globeStyleNames[W4BUI::geoOptions().style],true);
 panel->fillRoundRect(12,113,456,48,8,CARD);text(22,129,"Reposo / reloj",INK,2);char b[20];snprintf(b,sizeof(b),"%u min",idleSeconds[s.delayIndex]/60);button(274,119,186,36,b,true);
 panel->fillRoundRect(12,168,456,48,8,CARD);text(22,184,"Clima / ciudad",INK,2);button(252,174,208,36,cities[s.city].name,true,CARD,1);
 panel->fillRoundRect(12,223,456,48,8,CARD);text(22,239,"Audio",INK,2);button(190,229,132,36,s.voice?"VOZ":"TONO",true);snprintf(b,sizeof b,"%u %%",s.volume);button(329,229,131,36,b,true);
 panel->fillRoundRect(12,278,456,48,8,CARD);text(22,294,"IMU",INK,2);button(142,284,104,36,s.invertX?"X INV":"X NOR",s.invertX);button(252,284,104,36,s.invertY?"Y INV":"Y NOR",s.invertY);button(362,284,98,36,"CAL.");
 text(16,346,"Clima requiere reloj; IMU y sol, globo.",MUTED,1);
 text(16,365,message,AMBER,1);
 button(12,382,224,36,"SERVICIOS");button(244,382,224,36,"AVANZADO",true);
}
void drawCities(){
 using namespace W4BUI;header("Ciudad de clima");back();auto s=settings();
 for(int i=0;i<6;i++){int n=cityPage*6+i;if(n>=cityCount)break;button(12,55+i*50,456,44,cities[n].name,n==s.city);}
 button(12,369,224,46,"ANTERIOR");button(244,369,224,46,"SIGUIENTE");
}
uint32_t clockSignature(){auto w=W4BUI::weather();return uint32_t((time(nullptr)>=1700000000?time(nullptr):W4BUI::localRtcTime())/60)^W4BUI::settingStamp()^(w.updated*33u)^(uint32_t(W4BUI::state(W4BUI::WEATHER))<<24);}
void weatherIcon(int x,int y,int code,bool day){
 if(code<0){panel->drawCircle(x,y,24,MUTED);label(x-24,y-10,48,"?",MUTED,3,true);return;}
 if(code<=2){if(day){panel->fillCircle(x,y,21,AMBER);for(int k=0;k<8;k++){float a=k*.785398f;panel->drawLine(x+27*cosf(a),y+27*sinf(a),x+35*cosf(a),y+35*sinf(a),AMBER);}}
 else{panel->fillCircle(x,y,24,0xBDF7);panel->fillCircle(x+10,y-7,22,CARD);}}
 if(code>=2){uint16_t col=RGB565(173,198,220);panel->fillCircle(x-21,y+4,19,col);panel->fillCircle(x,y-5,26,col);panel->fillCircle(x+23,y+6,18,col);panel->fillRoundRect(x-39,y+3,78,25,9,col);}
 if(code>=51&&code<=99)for(int n=0;n<4;n++){int xx=x-26+n*17;if(code>=71&&code<=77)panel->fillCircle(xx,y+37,3,INK);else panel->drawLine(xx,y+32,xx-5,y+44,CYAN);}
}
void drawClock(){clockStamp=clockSignature();
 if(orbitalClock()){header(W4BUI::desktop().clock==4?"Mundo inteligente":"Reposo orbital");if(!globe)centered(190,"Globo en espera",MUTED,2);time_t tt=time(nullptr);if(tt<1700000000)tt=W4BUI::localRtcTime();tm tmv{};char h[12]="--:--";if(tt>=1700000000&&localtime_r(&tt,&tmv))strftime(h,sizeof(h),"%H:%M",&tmv);panel->fillRoundRect(12,372,456,52,9,CARD);text(22,379,h,INK,3,170);auto w=W4BUI::weather();char b[60];snprintf(b,sizeof(b),"%s",W4BUI::cities[W4BUI::settings().city].name);text(178,379,b,CYAN,1,270);if(w.valid&&w.city==W4BUI::settings().city){snprintf(b,sizeof(b),"%.0f C / %s%s",w.temp,W4BUI::weatherLabel(w.code),w.fromFlash?" (cache)":"");text(178,400,b,INK,1,270);}else text(178,400,W4BUI::weatherStatus(),MUTED,1,270);centered(447,"Toca para volver a Mundo",MUTED,1);return;}
 header("Reposo");
 panel->fillRoundRect(12,62,456,176,17,CARD);
 time_t now=time(nullptr);bool usingRtc=now<1700000000&&W4BUI::localRtcValid();if(usingRtc)now=W4BUI::localRtcTime();tm t{};char hr[12]="--:--",date[32]="Esperando NTP";
 bool synced=now>=1700000000&&localtime_r(&now,&t);
 if(synced){strftime(hr,sizeof(hr),"%H:%M",&t);strftime(date,sizeof(date),"%d/%m/%Y",&t);}
 auto d= W4BUI::desktop();if(d.clock==1&&synced){int cx=105,cy=149,r=69;panel->drawCircle(cx,cy,r,CYAN);for(int i=0;i<12;i++){float a=i*.5235988f;panel->drawLine(cx+cosf(a)*(r-8),cy+sinf(a)*(r-8),cx+cosf(a)*r,cy+sinf(a)*r,MUTED);}float ah=(t.tm_hour%12+t.tm_min/60.f)*.5235988f-1.5707963f,am=t.tm_min*.10471976f-1.5707963f;panel->drawLine(cx,cy,cx+cosf(ah)*39,cy+sinf(ah)*39,INK);panel->drawLine(cx,cy,cx+cosf(am)*58,cy+sinf(am)*58,CYAN);text(205,111,hr,INK,5,245);text(205,169,date,CYAN,2,245);}
 else if(d.clock==3){centered(92,userCallsign.c_str(),CYAN,5);centered(160,hr,INK,3);text(25,187,linkedNow()?"Red digital conectada":"Radio en escucha",MUTED,1);}
 else {centered(91,hr,INK,9);centered(183,date,CYAN,2);}centered(214,synced?(confirmedNtp()?"HORA LOCAL / NTP":"HORA LOCAL / RTC"):"SIN HORA SINCRONIZADA",MUTED,1);
 auto s=W4BUI::settings();auto w=W4BUI::weather();panel->fillRoundRect(12,248,456,174,17,CARD);
 text(26,259,W4BUI::cities[s.city].name,CYAN,2,426);bool valid=s.weather&&w.valid&&w.city==s.city;
 weatherIcon(74,330,valid?w.code:-1,w.day);
 if(valid){char b[80];snprintf(b,sizeof(b),"%.0f C",w.temp);text(130,290,b,INK,5,306);
  text(130,339,W4BUI::weatherLabel(w.code),MUTED,2,310);
  snprintf(b,sizeof(b),"ST %.0f C   HUM %.0f%%   %.0f km/h",w.apparent,w.humidity,w.wind);text(26,381,b,INK,1,426);
  char info[92];auto age=W4BUI::weatherAgeMinutes(w);if(age==UINT32_MAX)snprintf(info,sizeof(info),"Cache / hora pendiente");else snprintf(info,sizeof(info),"%s / hace %lu min",w.fromFlash?"Cache":w.viaPush?"LAN push":w.viaRelay?"LAN relay":"Open-Meteo",(unsigned long)age);text(26,402,info,MUTED,1,426);
 }else{const char* status=s.weather?W4BUI::weatherStatus():"Clima deshabilitado";text(130,300,status,INK,2,308);text(130,344,s.weather?(W4BUI::state(W4BUI::WEATHER)==W4BUI::LOW_MEMORY?"Ver relay LAN en web":"Esperando datos meteorologicos"):"Activar desde Servicios",MUTED,1,310);}
 centered(447,"Toca para volver a Mundo",MUTED,1);
}
#include "src/display/w4b_live_lcd.inc"
void drawWorldInfo(){
 panel->fillRoundRect(12,371,456,52,11,CARD);char b[110];
 snprintf(b,sizeof(b),"%s%s%s%s",demo>=0?"PRUEBA ": "",worldCall[0]?worldCall:"En escucha",worldName[0]?" / ":"",worldName);
 auto g=W4BUI::geoOptions();
 bool showFlag=drawCountryFlag(worldIso[0]?worldIso:(!worldCall[0]&&homeNow?g.home:nullptr),428,377);
 text(24,377,b,demo>=0?AMBER:liveCall?protocolColor(worldMode):INK,2,showFlag?394:430);
 if(homeNow&&demo<0&&!liveCall)snprintf(b,sizeof(b),"Reposo: %s%s%u",countryLabel(g.home),g.showCount?" / Paises ":"",g.showCount?dailyCount:0);
 else snprintf(b,sizeof(b),"%s%s%s",worldCountry[0]?worldCountry:worldCall[0]?"Origen no identificado":"Exploracion del globo",worldState[0]?" / ":"",worldState);
 if(homeNow&&!g.showCount&&!liveCall)snprintf(b,sizeof(b),"Reposo: %s",countryLabel(g.home));
 text(24,403,b,MUTED,1,270);
 if(worldTG&&worldMode==MMDVM_MODE_DMR)snprintf(b,sizeof(b),"DMR TG %lu%s",(unsigned long)worldTG,liveCall?(worldNetwork?" RED":" RF"):"");else snprintf(b,sizeof(b),"%s %s%s",mmdvmModeName(worldMode),worldDest,liveCall?(worldNetwork?" RED":" RF"):"");
 label(272,403,184,b,protocolColor(worldMode),1,true,true);
 worldInfoDirty=false;
}
// Atlas is the fixed main view. The link bar is independent of the last-heard card.
char worldLinkKey[128]{};
void worldLinkInfo(bool force=false){
 char dest[68]={},line[128]={},rx[17]={},tx[17]={};bool connected=linkedNow();
 switch(mmdvmActiveMode){
 case MMDVM_MODE_YSF:case MMDVM_MODE_DMR2YSF:case MMDVM_MODE_NXDN2YSF:case MMDVM_MODE_P252YSF:
  if(ysfSettings.reflName[0])snprintf(dest,sizeof dest,"%s%s",ysfOnFcs()?"FCS ":"YSF ",ysfSettings.reflName);break;
 case MMDVM_MODE_DSTAR:snprintf(dest,sizeof dest,"%s %c",dstarSettings.reflName,dstarSettings.reflModule);break;
 case MMDVM_MODE_M17: {String n=m17LinkedName();strlcpy(dest,n.c_str(),sizeof dest);break;}
 case MMDVM_MODE_NXDN:case MMDVM_MODE_DMR2NXDN:case MMDVM_MODE_YSF2NXDN:
  if(nxdnLink.s.reflId)snprintf(dest,sizeof dest,"NXDN TG %lu",(unsigned long)nxdnLink.s.reflId);break;
 case MMDVM_MODE_P25:case MMDVM_MODE_YSF2P25:
  if(p25Link.s.reflId)snprintf(dest,sizeof dest,"P25 TG %lu",(unsigned long)p25Link.s.reflId);break;
 case MMDVM_MODE_DMR:case MMDVM_MODE_YSF2DMR:case MMDVM_MODE_NXDN2DMR:
  if(dmrXlxActive()){String n=dmrXlxLabel();strlcpy(dest,n.c_str(),sizeof dest);}else strlcpy(dest,dmrServer.c_str(),sizeof dest);break;
 default:break;
 }
 uint32_t r=0,t=0;bool commanded=modemPresent&&mmdvmReady&&modemLastCommandedFrequency(r,t);
 uint32_t configR=uint32_t(int64_t(dmrRxFreq)+mmdvmRxOffset),configT=uint32_t(int64_t(dmrTxFreq)+mmdvmTxOffset);
 bool pending=commanded&&(r!=configR||t!=configT);
 if(!commanded){r=dmrRxFreq;t=dmrTxFreq;}
 W4BRfEntry::formatMHz(r,rx,sizeof rx);W4BRfEntry::formatMHz(t,tx,sizeof tx);
 snprintf(line,sizeof line,"%u/%u/%u/%u/%s/%s/%s",connected,modemPresent,commanded,pending,dest,rx,tx);
 if(!force&&!strcmp(line,worldLinkKey))return;strlcpy(worldLinkKey,line,sizeof worldLinkKey);
 panel->fillRoundRect(12,48,456,45,7,CARD);
 panel->fillCircle(22,59,4,connected?GREEN:AMBER);
 text(31,52,dest[0]?dest:liveTr("Sin reflector / servidor","No reflector / server","Kein Reflektor / Server"),connected?GREEN:INK,2,360);
 label(394,55,65,connected?"LINK":"OFF",connected?GREEN:AMBER,1,true,true);
 if(commanded){
  if(r==t)snprintf(line,sizeof line,"RF CMD  %s MHz  %s",rx,pending?"* AJUSTE PEND.":"SIMPLEX");
  else snprintf(line,sizeof line,"RF CMD  RX %s  TX %s MHz%s",rx,tx,pending?" *":"");
 }else snprintf(line,sizeof line,"RF CFG  %s / %s MHz  |  %s",rx,tx,liveTr("Sin modem listo","Modem not ready","Modem nicht bereit"));
 text(22,77,line,MUTED,1,438);
 if(!force)panel->flushRegion(12,48,456,45);
}
void worldPower(bool force){
 auto p=W4BPower::status();bool sta=WiFi.status()==WL_CONNECTED;int rssi=sta?WiFi.RSSI():0;unsigned bars=sta&&rssi<0?W4BPower::wifiBars(rssi):0;
 int pct=p.percent;
 // Signature reflects visible elements only. No background redraw when unchanged.
 uint32_t sig=bars|(uint32_t(sta)<<3)|(uint32_t(softAPActive)<<4)|(uint32_t(p.fresh)<<5)|(uint32_t(p.fresh&&p.raw.usb)<<6)|(uint32_t(p.fresh&&p.raw.present)<<7)|(uint32_t(pct+1)<<8)|(uint32_t(p.cal.source)<<16);
 static uint32_t old=UINT32_MAX;if(!force&&sig==old)return;old=sig;
 panel->fillRect(334,7,134,34,CARD);
 if(sta){for(int i=0;i<4;i++)panel->fillRect(338+i*6,35-(7+i*5),4,7+i*5,i<int(bars)?GREEN:LINE); }
 else label(336,17,28,softAPActive?"AP":"--",AMBER,1,true,true);
 panel->drawFastVLine(367,13,22,LINE);
 if(p.fresh&&p.raw.usb){label(374,16,90,"USB",GREEN,1,true,true);}
 else if(p.fresh&&p.raw.present){
  uint16_t color=pct<0?MUTED:pct<=15?RED:pct<=30?AMBER:GREEN;
  panel->drawRoundRect(374,15,33,19,3,color);panel->fillRect(407,20,3,9,color);
  if(pct>0)panel->fillRect(377,18,std::max(1,27*pct/100),13,color);
  char b[10];if(pct<0)strcpy(b,"--");else snprintf(b,sizeof b,"%s%d%%",p.cal.source==W4BPower::VOLTAGE?"~":"",pct);
  label(413,17,53,b,color,1,true,true);
 }else label(374,17,90,p.fresh?"BAT --":"--",MUTED,1,true,true);
 if(!force)panel->flushRegion(334,7,134,34);
}
void drawWorld(){
 header("Atlas Solar");bottom();auto s=W4BUI::settings();worldMeter();worldLinkInfo(true);drawWorldInfo();
 if(!globe||!globe->ready()){
  panel->drawRoundRect(16,98,448,224,10,LINE);
  centered(144,W4BUI::globeRecoveryHeld()?"Pausa de seguridad":s.globe?W4BUI::stateName(W4BUI::state(W4BUI::GLOBE)):"Atlas desactivado",AMBER,2);
  centered(187,message[0]?message:"El hotspot sigue operativo",MUTED,1);button(117,235,246,48,s.globe?"REINTENTAR":"ACTIVAR ATLAS",true);return;
 }
}
constexpr uint32_t BOOT_LOGO_MS=6000;
void bootLogo(){
 if(!W4BUI::settings().boot)return;W4BUI::setState(W4BUI::BOOT,W4BUI::RUNNING);
 digitalWrite(BL,BL_ON);panel->fillScreen(BG);bitmap((480-W4BBrand::W1)/2,64,W4BBrand::LOGO1,W4BBrand::W1,W4BBrand::H1);
 centered(304,"By Pablo Arrieta",INK,3);
 // Draw the copyright sign as a glyph-independent circle + C (FreeSans ASCII subset).
 panel->drawCircle(204,350,9,CYAN);label(195,343,18,"C",CYAN,1,true,true);
 label(216,343,61,"2027",CYAN,1,false,true);
 centered(378,"Waveshare 4B / Release 1",CYAN,2);
 centered(417,"Original: PD2EMC y PD8JO",MUTED,1);
 panel->flush();
}
void serviceGlobe(bool suspend){
 using namespace W4BUI;auto s=settings();bool use=(wanted(GLOBE)||(orbitalClock()&&s.globe&&!runtimePaused(GLOBE)))&&!suspend&&!backlightOff&&!globeRecoveryHeld();
 if(globe&&!use){manualPanAt=0;globe->~Globe();free(globe);globe=nullptr;worldKey[0]=0;lastGlobeAttempt=0;addLogMessage("[W4B Desktop] Mundo suspendido, buffers PSRAM liberados");}
 if(!use){if(s.globe)setState(GLOBE,SUSPENDED);if(s.solar)setState(SOLAR,SUSPENDED);return;}
 if(!globe){
  // No internal-RAM threshold: this region and its object are strictly PSRAM.
  // Check the largest contiguous PSRAM block as well as total, not the Wi-Fi heap.
  if(lastGlobeAttempt&&millis()-lastGlobeAttempt<2000)return;lastGlobeAttempt=millis();
  if(ESP.getFreePsram()<(effectiveStyle()==STYLE_SOLAR?225000u:350000u)||heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)<W4BGlobe::DIAMETER*W4BGlobe::DIAMETER*2u){setState(GLOBE,LOW_MEMORY);return;}
  void* ptr=heap_caps_malloc(sizeof(W4BGlobe::Globe),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  if(ptr){globe=new(ptr) W4BGlobe::Globe;globe->setStyle(effectiveStyle());if(!globe->begin()){globe->~Globe();free(globe);globe=nullptr;}}
  setState(GLOBE,globe?RUNNING:LOW_MEMORY);if(globe){reloadRecent();auto g=geoOptions();float la=-35,lo=-65;findCountryLatLon(g.home,la,lo);globe->focus(la,lo,g.home,true,false);worldKey[0]=0;lastFrame=0;full=true;addLogMessage("[W4B Desktop] Mundo activo: region PSRAM de 320x320");}
 }
 if(globe){globe->showRecent(flag(HISTORY_MAP));globe->setStyle(effectiveStyle());globe->setTransition(geoOptions().transition);time_t solarTime=time(nullptr);if(solarTime<1700000000)solarTime=localRtcTime();globe->setSolar(solarTime,s.solar&&!runtimePaused(SOLAR));auto t=tiltRate();globe->setTilt(s.imu&&t.valid,t.lon,t.lat);setState(GLOBE,RUNNING);}
 if(s.solar)setState(SOLAR,globe&&time(nullptr)>=1700000000?RUNNING:WAITING);
}
void pollCall(uint32_t now){
 using namespace W4BUI;
 auto c=getDmrCallInfo();bool live=c.active&&(int32_t)(c.displayUntil-now)>0;bool busy=live||radioBusy();
 auto desk=desktop();
 static bool wasBusy=false;bool newCall=live&&(!liveCall||callStart!=c.startMillis);bool rising=busy&&!wasBusy;
 if(busy){lastActivity=now;lastRadioSeen=now;if(backlightOff)setBacklight(false);
  bool protect=livePage(page)||page==STYLE_PICK||page==MAP_TEST||page==TERMINAL||page==TERMINAL_CFG||TouchAdmin::isPage(page)||TouchAdmin::inNativeMenu()||page==PASSWORD||page==CONNECTING||page==SCAN||page==WIFI||page==RESET_CONFIRM||page==OTA||page==QR_VIEW||page==PROFILES||page==HW_TEST||page==LCD_LAB||page==MODE_SELECT||page==MSG_EDIT||page==MSG_COMPOSE||page==MSG_CFG||page==MSG_BROKER||page==MSG_CLEAR;
  if((page==CLOCK_VIEW||page==ABOUT)||((newCall||rising)&&(desk.flags&AUTO_WORLD)&&!protect&&page!=WORLD)){
   beforeCall=page;autoCallPage=true;autoClock=false;go(WORLD);
  }
  if(newCall){callStart=c.startMillis;demo=-1;worldSpin=false;manualSpin=manualHome=false;manualPanAt=0;worldKey[0]=0;event(TR_RADIO,TL_INFO,c.fromNetwork?"Comunicacion desde red":"Comunicacion RF");
   if(!keyMuted&&((c.fromNetwork&&(desk.flags&NET_TONE))||(!c.fromNetwork&&(desk.flags&RF_TONE))))notify(c.mode==MMDVM_MODE_DMR&&isFavoriteTg(c.talkgroup)&&(desk.flags&FAV_TONE)?Cue::FAVORITE:Cue::CALL);
  }
 }
 if(liveCall&&!live){event(TR_RADIO,TL_INFO,"Fin de comunicacion");if(!keyMuted&&(desk.flags&END_TONE))notify(Cue::END);
 }
 if(!busy&&wasBusy){if(autoCallPage&&(desk.flags&RETURN_PAGE)&&page==WORLD&&beforeCall!=CLOCK_VIEW&&beforeCall!=ABOUT)go(beforeCall);autoCallPage=false;}wasBusy=busy;
 liveCall=live;
 auto g=geoOptions();time_t tt=time(nullptr);if(tt<1700000000)tt=localRtcTime();tm local{};if(tt>=1700000000&&localtime_r(&tt,&local)){uint16_t day=uint16_t((local.tm_year-100)*366+local.tm_yday);if(dailyDate&&day!=dailyDate){memset(dailyBits,0,sizeof(dailyBits));dailyCount=0;if(globe)globe->clearRecent();worldKey[0]=0;}dailyDate=day;}
 if(live){float a,b;const char* iso=nullptr;bool found=findCountryLatLon(c.country,a,b,&iso);if(!found)found=findCountryLatLon(countryFromCallsign(c.callsign),a,b,&iso);if(found&&iso){auto old=dailyCount;recordCountry(iso);if(globe&&old!=dailyCount)globe->recent(a,b);}}
 if(page!=WORLD&&!orbitalClock())return;
 uint8_t motion=orbitalClock()?(desk.clock==4?MOTION_SMART:MOTION_CONTINUOUS):g.motion;
 bool hold=live||demo>=0||(lastRadioSeen&&now-lastRadioSeen<uint32_t(RETURN_SECONDS[g.returnIndex])*1000u);
 if(manualPanAt&&now-manualPanAt>=uint32_t(RETURN_SECONDS[g.returnIndex])*1000u){manualPanAt=0;worldKey[0]=0;}
 auto camera=cameraDecision(motion,hold,manualSpin&&!orbitalClock(),manualHome&&!orbitalClock());
 if(manualPanAt){camera.home=false;camera.spin=false;}homeNow=camera.home;worldSpin=camera.spin;
 String call,origin,name,province,city,dest;uint32_t tg=0;uint8_t mode=mmdvmActiveMode;bool fromNetwork=false;
 if(live){call=c.callsign.length()?c.callsign:c.id;origin=c.country;name=c.name;province=c.state;city=c.city;tg=c.talkgroup;mode=c.mode;dest=c.dest;fromNetwork=c.fromNetwork;}
 else if(demo>=0){const char* cs[]={"LU1FXX","EA0TEST","DL0TEST","JA0TEST","PY0TEST","K0TEST","LU1HXX","LW1MXX"};const char* co[]={"Argentina","Spain","Germany","Japan","Brazil","United States","Argentina","Argentina"};const char* states[]={"","","","","","","",""};const uint16_t talk[]={722,214,262,440,724,3100,722,722};call=cs[demo];origin=co[demo];province=states[demo];tg=talk[demo];name="Mapa de prueba";}
 else{auto h=getDmrLastHeard();if(h.valid){call=h.callsign.length()?h.callsign:h.id;origin=h.country;name=h.name;province=h.state;city=h.city;tg=h.talkgroup;mode=h.mode;dest=h.dest;fromNetwork=h.fromNetwork;}}
 char key[256];snprintf(key,sizeof(key),"%s|%s|%s|%s|%s|%lu|%d|%d|%u|%s|%s|%u|%u|%u",call.c_str(),origin.c_str(),name.c_str(),province.c_str(),city.c_str(),(unsigned long)tg,worldSpin,homeNow,mode,dest.c_str(),g.home,live,settings().region,fromNetwork);
 if(!strcmp(key,worldKey))return;strlcpy(worldKey,key,sizeof(worldKey));strlcpy(worldCall,call.c_str(),sizeof(worldCall));strlcpy(worldName,name.c_str(),sizeof(worldName));strlcpy(worldDest,dest.c_str(),sizeof(worldDest));worldTG=tg;worldMode=mode;worldNetwork=fromNetwork;
 float lat=0,lon=0;const char*iso=nullptr;located=findCountryLatLon(origin,lat,lon,&iso);if(!located&&call.length()){origin=countryFromCallsign(call);located=findCountryLatLon(origin,lat,lon,&iso);}
 const char* countryName=origin.c_str();if(located&&iso)for(auto&e:W4B_COUNTRY_ES)if(!strcmp(e.iso,iso)){countryName=e.name;break;}
 strlcpy(worldCountry,located?countryName:"",sizeof(worldCountry));strlcpy(worldIso,located&&iso?iso:"",sizeof(worldIso));
 strlcpy(worldState,city.c_str(),sizeof(worldState));
 if(live&&located&&iso){uint16_t old=dailyCount;recordCountry(iso);if(globe&&old!=dailyCount)globe->recent(lat,lon);}
 if(globe&&!manualPanAt){
  if(worldSpin){globe->clearFocus();}
  else if(homeNow||!located){float la=-35,lo=-65;findCountryLatLon(g.home,la,lo);globe->focus(la,lo,g.home,false,false);}
  else {uint8_t p=settings().region&&iso&&!strcmp(iso,"AR")?W4BGlobe::provinceFromLocation(province.c_str(),city.c_str(),call.c_str()):0;if(p)globe->focusProvince(p);else globe->focus(lat,lon,iso);}
 }
 if(page==WORLD){worldInfoDirty=true;}

}
void drawAdvanced(){
 using namespace W4BUI;auto s=settings();header("Avanzado");back();
 const char* names[]={"Mundo inteligente","Aviso de llamada","Apagar en reposo","KEY3 / EXIO4","Orientacion LCD","Clima desde LAN","MQTT actividad"};
 bool flags[]={geoOptions().motion==MOTION_SMART,s.chime,s.screenOff,s.key3,false,s.weatherPush,s.telemetry};
 for(int i=0;i<7;i++){int y=57+i*51;menuCard(12,y,456,46);text(22,y+14,names[i],INK,2,290);char b[20];snprintf(b,sizeof(b),"%u grados",s.rotation*90);button(336,y+6,124,34,i==4?b:flags[i]?"ON":"OFF",i==4||flags[i]);}
}
void drawProfiles(){header("Perfiles");back();for(int i=0;i<W4BUI::PROFILE_COUNT;i++){int y=57+i*79;char n[40],b[66];uint8_t mode=0;bool valid=W4BUI::profileLabel(i,n,sizeof(n),&mode);menuCard(12,y,456,72);snprintf(b,sizeof(b),"%s%s%s",n,valid?" / ":"",valid?mmdvmModeName(mode):"");text(22,y+8,b,INK,2,420);button(22,y+33,208,33,"GUARDAR ACTUAL");button(238,y+33,220,33,profileSelected==i?"CONFIRMAR REINICIO":"CARGAR",valid,CARD2,1);}text(16,391,message,AMBER,1);}
void drawActivity(){header("Actividad");back();auto today=getDmrToday();char b[60];snprintf(b,sizeof(b),"%u",today.calls);tile(12,57,146,68,"Llamadas",b,CYAN);snprintf(b,sizeof(b),"%u",today.rfCalls);tile(167,57,146,68,"RF propia",b,GREEN);snprintf(b,sizeof(b),"%lu min",(unsigned long)today.airSec/60);tile(322,57,146,68,"Tiempo",b,AMBER);
 // A bounded temporary copy of upstream history; no additional permanent log or task.
 auto* h=new(std::nothrow) DmrLastHeard[5];if(!h){text(20,152,"Sin memoria; reintente",AMBER);return;}int n=getDmrCallHistoryList(h,5);
 for(int i=0;i<n;i++){int y=135+i*56;menuCard(12,y,456,50);snprintf(b,sizeof(b),"%s / %s",h[i].callsign.length()?h[i].callsign.c_str():h[i].id.c_str(),h[i].name.c_str());text(22,y+5,b,INK,2,330);snprintf(b,sizeof(b),"%s  %s",h[i].time.c_str(),h[i].country.c_str());text(22,y+29,b,MUTED,1,260);if(h[i].mode==MMDVM_MODE_DMR)snprintf(b,sizeof(b),"TG %lu",(unsigned long)h[i].talkgroup);else snprintf(b,sizeof(b),"%s",mmdvmModeName(h[i].mode));label(350,y+18,110,b,CYAN,1,true,true);}
 delete[] h;if(!n)text(22,152,"Sin llamadas registradas",MUTED);}
void drawAbout(bool base=true){if(base){header(W4BAdmin::tr({"Acerca de / Desliza","About / Swipe","Info / Wischen"}));back();}panel->fillRect(0,50,480,377,BG);
 int y=58-aboutPos;
 auto brand=[&](const uint16_t*p,int w,int h,int pos){int yy=y+pos;int top=std::max(51,yy),bottom=std::min(425,yy+h);if(top<bottom)bitmap((480-w)/2,top,p+(top-yy)*w,w,bottom-top);};
 auto line=[&](int pos,const char*t,uint16_t color=INK,int fs=2){int yy=y+pos;if(yy>=52&&yy<394)centered(yy,t,color,fs);};
 brand(W4BBrand::ABOUT1,W4BBrand::AW1,W4BBrand::AH1,0);line(170,"ESP32 MMDVM Hotspot",CYAN,2);line(198,"PD2EMC y PD8JO",INK);line(226,"Adaptacion Waveshare 4B: Pablo Arrieta (2027)",MUTED,1);
 brand(W4BBrand::LOGO2,W4BBrand::W2,W4BBrand::H2,256);line(360,"Circulo de Radioaficionados LU5FB",CYAN,2);line(390,"Rosario, Argentina",MUTED,1);
 brand(W4BBrand::LOGO3,W4BBrand::W3,W4BBrand::H3,420);line(552,"Digital Voice Argentina Link",CYAN,2);line(580,"YSF / DMR / D-STAR",MUTED,1);line(606,"Licencia de radioaficionados no comercial",MUTED,1);line(632,firmwareVersion.c_str(),CYAN,1);line(658,"73!",GREEN,3);
 panel->fillRect(474,54,3,366,CARD2);panel->fillRect(474,54+aboutPos*170/340,3,196,CYAN);
}
bool appendQr(char*dst,size_t cap,size_t&used,const char*src,bool escape){for(;*src;src++){if(escape&&strchr("\\;,:\"",*src)){if(used+2>=cap)return false;dst[used++]='\\';}if(used+1>=cap)return false;dst[used++]=*src;}dst[used]=0;return true;}
void drawQr(){header("Conectar Wi-Fi");back();
 if(!softAPActive){centered(120,"SoftAP no activo",AMBER,3);button(12,248,456,52,"CONFIGURAR WI-FI");return;}
 char payload[240]={};size_t n=0;
 bool ok=appendQr(payload,sizeof(payload),n,wifiApPassword.length()?"WIFI:T:WPA;S:":"WIFI:T:nopass;S:",false)&&appendQr(payload,sizeof(payload),n,wifiApSsid.c_str(),true)&&appendQr(payload,sizeof(payload),n,";P:",false)&&appendQr(payload,sizeof(payload),n,wifiApPassword.c_str(),true)&&appendQr(payload,sizeof(payload),n,";;",false);
 uint8_t work[qrcodegen_BUFFER_LEN_FOR_VERSION(12)],qr[qrcodegen_BUFFER_LEN_FOR_VERSION(12)];
 if(ok)ok=qrcodegen_encodeText(payload,work,qr,qrcodegen_Ecc_MEDIUM,1,12,qrcodegen_Mask_AUTO,true);
 if(ok){int size=qrcodegen_getSize(qr);int m=240/(size+8),w=m*(size+8),x=(480-w)/2,y=64;panel->fillRect(x,y,w,w,0xffff);for(int i=0;i<size;i++)for(int j=0;j<size;j++)if(qrcodegen_getModule(qr,j,i))panel->fillRect(x+(j+4)*m,y+(i+4)*m,m,m,0);}
 else centered(135,"QR no disponible",AMBER,2);
 memset(payload,0,sizeof(payload));memset(work,0,sizeof(work));memset(qr,0,sizeof(qr));
 centered(311,wifiApSsid.c_str(),CYAN,2);centered(339,WiFi.softAPIP().toString().c_str(),INK,2);
 centered(366,wifiApDhcpReady()?"DHCP activo":"DHCP pendiente",wifiApDhcpReady()?GREEN:AMBER,1);
 button(12,389,456,34,"BUSCAR REDES",true);
}
void drawWifi(){
 header("Configurar Wi-Fi");button(12,199,456,62,"BUSCAR REDES",true);
 button(12,270,456,57,"ACTIVAR SOFTAP MANUAL");
 button(12,335,456,57,"VOLVER A REDES GUARDADAS");bottom();
}
void wifiStatus(){
 bool sta=WiFi.status()==WL_CONNECTED,ap=softAPActive;String ssid=sta?WiFi.SSID():ap?wifiApSsid:"Sin red";
 String ip=sta?WiFi.localIP().toString():ap?WiFi.softAPIP().toString():"-";
 char b[240];snprintf(b,sizeof(b),"%s|%s|%d|%d|%d|%s",ssid.c_str(),ip.c_str(),wifiApDhcpReady(),wifiManualAP(),wifiManualApBusy(),message);
 if(!strcmp(lastStatus,b))return;strlcpy(lastStatus,b,sizeof(lastStatus));dirty=true;
 panel->fillRoundRect(12,57,456,132,8,CARD);text(24,68,ssid.c_str(),INK,2,420);
 text(24,94,ip.c_str(),CYAN,3);text(24,129,wifiManualApBusy()?"Aplicando...":ap?(wifiApDhcpReady()?"AP / DHCP ACTIVO":"AP / DHCP REINTENTO"):sta?"Conectado a Wi-Fi":"Sin conexion",ap&& !wifiApDhcpReady()?AMBER:GREEN);
 text(24,157,message,MUTED,1,300);if(ap)button(362,146,90,32,"QR",true);
}
void drawScan(){
 header("Redes cercanas");back();
 auto st=wifiLocalScanState();if(st==SCAN_RUNNING||st==SCAN_QUEUED){text(18,84,"Buscando redes...",AMBER,3);text(18,126,"Puede tardar varios segundos.");return;}
 if(!networks)networks=(LocalWifiNetwork*)heap_caps_calloc(LOCAL_WIFI_MAX,sizeof(LocalWifiNetwork),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
 if(!networks){netCount=0;text(18,84,"PSRAM insuficiente",AMBER,2);button(12,145,456,58,"REINTENTAR",true);return;}
 netCount=wifiLocalScanResults(networks,LOCAL_WIFI_MAX);
 if(st==SCAN_FAILED||!netCount){text(18,80,"No se encontraron redes.",AMBER);button(12,145,456,58,"REINTENTAR",true);return;}
 if(scrollPage*5>=netCount)scrollPage=0;
 for(int r=0;r<5;r++){int i=scrollPage*5+r;if(i>=netCount)break;int y=54+r*61;menuCard(12,y,456,54);
  text(22,y+8,networks[i].ssid,INK,2,350);char b[35];snprintf(b,sizeof(b),"%s  %d dBm",networks[i].secure?"Clave":"Abierta",networks[i].rssi);text(22,y+32,b,MUTED,1);
  text(428,y+18,">",CYAN,2);
 }
 button(12,365,146,48,"ANT.");button(167,365,146,48,"ESCANEAR");button(322,365,146,48,"SIG.");
}
// Key glyphs share a true font baseline, rather than aligning the top of
// each character bounding box (which made the decimal dot appear too high).
void drawKeyboard(W4BKeyboard::Layout layout){
 using namespace W4BKeyboard;
 visit(layout,[&](const Key&k){
  if(k.code==Shift||k.code==Delete||k.code==Clear||k.code==' '){
   const char*name=k.code==Shift?"SHIFT":k.code==Delete?"DEL":k.code==Clear?W4BAdmin::tr({"LIMPIAR","CLEAR","LEEREN"}):W4BAdmin::tr({"ESPACIO","SPACE","LEERZEICHEN"});
   button(k.x,k.y,k.w,k.h,name,k.code==Shift&&layout==Upper,CARD,1);return;
  }
  panel->fillRoundRect(k.x,k.y,k.w,k.h,7,CARD2);
  const char ch[]={k.code,0};panel->setFont(chooseFont(2,true));panel->setTextSize(1);panel->setTextColor(INK);
  int16_t bx=0,by=0;uint16_t w=0,h=0;panel->getTextBounds(ch,0,0,&bx,&by,&w,&h);
  panel->setCursor(k.x+(k.w-int(w))/2-bx,k.y+(k.h+17)/2);
  panel->print(ch);
 });
}
void drawKeyboardControls(const char*fourth,const char*ok="OK"){
 const char* caps[]={keyMode==1?"abc":"ABC",keyMode==2?"ABC":"#+=","DEL",fourth,ok};
 for(int i=0;i<5;i++)button(4+i*96,373,90,40,caps[i],i==4,CARD,1);
}
void drawNumericControls(){
 button(12,373,148,42,W4BAdmin::tr({"LIMPIAR","CLEAR","LEEREN"}),false,CARD,1);
 button(164,373,148,42,"DEL",false,CARD,1);button(316,373,148,42,"OK",true,CARD,1);
}
void passwordField(){
 panel->fillRoundRect(12,83,456,64,6,CARD);
 char b[65];unsigned start=passLen>35?passLen-35:0;
 int n=passLen-start;for(int i=0;i<n;i++)b[i]=showPassword?password[start+i]:'*';b[n]=0;
 text(22,94,n?b:"Clave de Wi-Fi",n?INK:MUTED,2,425);char count[32];snprintf(count,sizeof(count),"%u / 64  %s",passLen,message);text(22,124,count,MUTED,1,420);
}
void drawPassword(){
 header("Clave Wi-Fi");text(16,55,selectedSsid,CYAN,2,447);passwordField();
 drawKeyboard(W4BKeyboard::alphabet(keyMode));
 drawKeyboardControls(showPassword?W4BAdmin::tr({"OCULTAR","HIDE","AUSBLENDEN"}):W4BAdmin::tr({"MOSTRAR","SHOW","ANZEIGEN"}));
 back();
}
void drawConnecting(){header("Conectando");text(18,77,selectedSsid,CYAN,3,445);text(18,131,message,INK,2);text(18,175,"Se guarda solo si conecta.",MUTED,2);back();}
void drawReset(){header("Restablecer");text(18,72,"Se borraran las preferencias:",AMBER,2);text(18,111,"Wi-Fi, DMR y claves de usuario.",INK);text(18,149,"No se borra el firmware.",INK);text(18,188,"El hardware sigue fijo.",INK);button(12,263,456,68,"CONFIRMAR BORRADO",false,0x792B);back();}
// Render only when the OTA owner has released its flash-quiet guard.
void drawOta(){
 auto p=W4BOta::progress();header(W4BAdmin::tr({"Actualizacion del firmware","Firmware update","Firmware-Update"}));
 if(p.phase==6){centered(128,W4BAdmin::tr({"Confirmando arranque","Confirming boot","Start bestaetigen"}),CYAN,3);centered(205,W4BAdmin::tr({"No desconecte el equipo","Do not disconnect","Nicht ausschalten"}),AMBER,2);centered(255,W4BAdmin::tr({"El LCD se pausara brevemente","LCD pauses briefly","LCD pausiert kurz"}),MUTED,1);return;}
 if(p.phase==5){centered(132,W4BAdmin::tr({"Reiniciando equipo","Restarting device","Geraet startet neu"}),CYAN,3);centered(204,W4BAdmin::tr({"No desconecte el equipo","Do not disconnect","Nicht ausschalten"}),AMBER,2);return;}
 const char* title=p.phase==4?W4BAdmin::tr({"Imagen verificada","Image verified","Image geprueft"}):p.phase==2?W4BAdmin::tr({"Escribiendo en Flash","Writing flash","Flash schreiben"}):p.phase==3?W4BAdmin::tr({"Verificando","Verifying","Pruefung"}):p.phase==5?W4BAdmin::tr({"Reiniciando","Restarting","Neustart"}):W4BAdmin::tr({"Recibiendo firmware","Receiving firmware","Empfange Firmware"});
 centered(83,title,CYAN,3);
 auto bar=[&](int y,const char*name,uint32_t count,uint16_t color){
  menuCard(16,y,448,100,color);text(32,y+10,name,INK,2,330);
  unsigned percent=p.total?std::min(100u,unsigned(uint64_t(count)*100/p.total)):0;
  char b[50];snprintf(b,sizeof b,"%u%%  |  %lu / %lu KiB",percent,(unsigned long)(count/1024),(unsigned long)(p.total/1024));text(32,y+40,b,color,2,420);
  constexpr unsigned blocks=16,blockWidth=22,pitch=26;
  unsigned filled=p.total?std::min(blocks*blockWidth,unsigned(uint64_t(count)*blocks*blockWidth/p.total)):0;
  for(unsigned i=0;i<blocks;i++){
   int x=32+i*pitch;panel->fillRoundRect(x,y+72,blockWidth,15,3,CARD2);
   unsigned n=filled>i*blockWidth?std::min(blockWidth,filled-i*blockWidth):0;
   if(n)panel->fillRoundRect(x,y+72,n,15,std::min(3u,n/2),color);
  }
 };
 bar(134,W4BAdmin::tr({"Recibido","Received","Empfangen"}),p.received,CYAN);
 bar(245,W4BAdmin::tr({"Escrito en Flash","Written to flash","In Flash geschrieben"}),p.written,GREEN);
 centered(366,p.phase==2?W4BAdmin::tr({"La pantalla se pausara unos instantes","Display will pause during flash","Anzeige pausiert beim Schreiben"}):p.phase==4?W4BAdmin::tr({"Imagen lista: autorice desde la web","Image ready: authorize in web","Image bereit: im Web bestaetigen"}):W4BAdmin::tr({"No desconecte el equipo","Do not disconnect","Nicht ausschalten"}),AMBER,1);
 centered(399,p.phase==2?W4BAdmin::tr({"NO DESCONECTE; consulte la web","DO NOT DISCONNECT; check web","NICHT AUSSCHALTEN; Web beachten"}):p.phase==4?W4BAdmin::tr({"Firmware > Activar / Flash firmware","Firmware > Activate / Flash firmware","Firmware > Aktivieren"}):W4BAdmin::tr({"LCD en pausa durante escritura","LCD pauses while writing flash","LCD pausiert beim Schreiben"}),MUTED,1);
}

bool requestScan(){if(wifiRequestLocalScan()||wifiLocalScanState()==SCAN_QUEUED||wifiLocalScanState()==SCAN_RUNNING){scrollPage=0;lastScan=SCAN_IDLE;go(SCAN);return true;}msg("Wi-Fi ocupado, reintente");return false;}
void connectSelected(){
 if(secure&&passLen<8){msg("Minimo 8 caracteres");passwordField();panel->flushRegion(12,83,456,64);return;}
 if(!wifiRequestTry(String(selectedSsid),String(password),WIFI_SAVE_ANY)){msg("Wi-Fi ocupado");passwordField();panel->flushRegion(12,83,456,64);return;}
 erasePassword();msg("Probando red...");go(CONNECTING);
}
void configRow(int i,const char* name,const char* val,bool on=true){int y=56+i*50;menuCard(12,y,456,46);text(22,y+14,name,INK,2,284);button(310,y+6,150,34,val,on,CARD2,1);}
// Messaging UI: same fixed keyboard and page policy, no separate LVGL task.
void drawMessages(){
 header("Mensajes");back();auto st=W4BMsg::summary();auto c=W4BMsg::config();char b[88];
 snprintf(b,sizeof(b),"%s / %s / Cola %u/4",c.enabled?(st.ready?"Activo":"PSRAM baja"):"Desactivado",st.connected?"MQTT OK":"MQTT sin enlace",st.pending);text(16,55,b,st.connected?GREEN:MUTED,1,450);
 button(12,79,224,42,"NUEVO",c.enabled&&c.ip);button(244,79,224,42,"CONFIG",true);
 if(msgPage*4>=st.count)msgPage=st.count?(st.count-1)/4:0;
 for(unsigned j=0;j<4;j++){W4BMsg::Entry e{};if(!W4BMsg::item(msgPage*4+j,e))break;int y=130+j*58;menuCard(12,y,456,53);snprintf(b,sizeof(b),"%s  /  %s",W4BMsg::statusName(e.status),e.peer);text(22,y+5,b,e.status==W4BMsg::RECEIVED?GREEN:CYAN,1,430);text(22,y+25,e.text,INK,1,422);}
 if(!st.count)centered(220,"Sin mensajes de sesion",MUTED,2);
 button(12,370,140,43,"ANT.",false,CARD2,1);button(170,370,140,43,"BORRAR",false,CARD2,1);button(328,370,140,43,"SIG.",false,CARD2,1);
}
void drawMsgCfg(){
 header("Mensajeria");back();auto c=W4BMsg::config();configRow(0,"Servicio",c.enabled?"ON":"OFF",c.enabled);configRow(1,"Mensajes IP",c.ip?"ON":"OFF",c.ip);configRow(2,"Monitor DMR",c.monitor?"ON":"OFF",c.monitor);configRow(3,"Aviso audible",c.alert?"ON":"OFF",c.alert);configRow(4,"Nodo",c.node);configRow(5,"Grupo",c.group);button(12,361,456,42,"BROKER MQTT",true);text(16,412,message,MUTED,1,445);
}
void drawMsgCompose(){
 header("Nuevo mensaje");back();
 button(12,62,456,54,msgTo[0]?msgTo:"ELEGIR DESTINO",true,CARD,1);
 panel->fillRoundRect(12,127,456,123,8,CARD);
 for(unsigned i=0;i<4;i++){unsigned pos=i*32;if(pos>=strlen(msgBody))break;char line[33];strlcpy(line,msgBody+pos,sizeof(line));text(22,137+i*26,line,INK,1,430);}
 if(!msgBody[0])text(22,151,"Toque para escribir hasta 120 caracteres",MUTED,1,430);
 text(18,266,"Texto IP; no transmite por RF.",MUTED,1);button(12,301,224,55,"EDITAR TEXTO");button(244,301,224,55,"ENVIAR",true);text(18,380,message,AMBER,1,438);
}
void drawMsgDetail(){
 header(W4BMsg::statusName(msgSelected.status));back();text(18,70,msgSelected.peer,CYAN,3,440);
 for(unsigned i=0;i<5;i++){unsigned pos=i*28;if(pos>=strlen(msgSelected.text))break;char line[29];strlcpy(line,msgSelected.text+pos,sizeof(line));text(18,132+i*43,line,INK,2,444);}
 text(18,374,msgSelected.status==W4BMsg::DMR_EVENT?"Solo metadatos de la cabecera DMR":"Historial de sesion / PSRAM",MUTED,1);if(msgSelected.status==W4BMsg::RECEIVED)button(292,372,176,45,"RESPONDER",true,CARD2,1);
}
void drawMsgBroker(){
 header("Broker MQTT");back();if(!brokerValid){centered(150,"Ajustes no disponibles",AMBER,2);return;}
 char port[12];snprintf(port,sizeof(port),"%u",msgBroker.port);
 configRow(0,"MQTT general",msgBroker.enabled?"ON":"OFF",msgBroker.enabled);configRow(1,"Servidor",msgBroker.host);configRow(2,"Puerto",port);configRow(3,"Usuario",msgBroker.user[0]?msgBroker.user:"(vacio)");configRow(4,"Clave",msgBroker.password[0]?"********":"(vacia)");
 button(12,318,224,48,"GUARDAR",true,CARD2,1);button(244,318,224,48,"CANCELAR PEND.",false,CARD2,1);
 text(18,379,brokerPending?"Pendiente: reiniciar para aplicar":"Se aplicara al reiniciar el equipo",MUTED,1,445);text(18,409,message,AMBER,1,440);
}
void editMessage(uint8_t field,Page backPage,const char* val,uint8_t max){msgField=field;msgEditBack=backPage;msgMax=max;strlcpy(msgEdit,val,std::min(sizeof(msgEdit),size_t(max)+1));msgLen=strlen(msgEdit);keyMode=0;msg("");go(MSG_EDIT);}
void drawMsgEditField(){
 panel->fillRoundRect(12,54,456,88,7,CARD);char b[39];unsigned off=msgLen>72?msgLen-72:0;
 for(unsigned i=0;i<2;i++){unsigned start=off+i*36;if(start>=msgLen)break;size_t n=std::min(size_t(36),size_t(msgLen-start));for(unsigned j=0;j<n;j++)b[j]=msgField==7?'*':msgEdit[start+j];b[n]=0;text(20,61+i*25,b,INK,1,430);}
 snprintf(b,sizeof(b),"%u / %u",msgLen,msgMax);text(20,117,b,MUTED,1,120);text(145,117,message,AMBER,1,310);
  }
void drawMsgEdit(){const char* titles[]={"Destino","Texto","Nodo","Grupo","Servidor","Puerto","Usuario","Clave MQTT"};header(titles[msgField]);back();drawMsgEditField();
 if(msgField==5){drawKeyboard(W4BKeyboard::Numeric);drawNumericControls();}
 else{drawKeyboard(W4BKeyboard::alphabet(keyMode));drawKeyboardControls(W4BAdmin::tr({"LIMPIAR","CLEAR","LEEREN"}));}
}
void openBroker(){brokerValid=W4BMsg::brokerConfig(msgBroker,brokerPending);msg("");go(MSG_BROKER);}
void finishMsgEdit(){
 bool ok=true;
 if(msgField==0||msgField==2||msgField==3)ok=W4BMsg::nameOK(msgEdit);else if(msgField==1)ok=!msgEdit[0]||W4BMsg::textOK(msgEdit);
 if(!ok){msg("Caracteres no validos");full=true;return;}
 if(msgField==0)strlcpy(msgTo,msgEdit,sizeof(msgTo));else if(msgField==1)strlcpy(msgBody,msgEdit,sizeof(msgBody));
 else if(msgField==2||msgField==3){auto c=W4BMsg::config();strlcpy(msgField==2?c.node:c.group,msgEdit,sizeof(c.node));ok=W4BMsg::save(c);}
 else if(msgField==4)strlcpy(msgBroker.host,msgEdit,sizeof(msgBroker.host));
 else if(msgField==5){char* end=nullptr;unsigned long p=strtoul(msgEdit,&end,10);if(!*msgEdit||*end||!p||p>65535){msg("Puerto invalido");full=true;return;}msgBroker.port=p;}
 else if(msgField==6)strlcpy(msgBroker.user,msgEdit,sizeof(msgBroker.user));else if(msgField==7)strlcpy(msgBroker.password,msgEdit,sizeof(msgBroker.password));
 memset(msgEdit,0,sizeof(msgEdit));msg(ok?"":"No se pudo guardar");go(msgEditBack);
}
bool touchMessage(int x,int y){
 if(page<MESSAGES||page>MSG_CLEAR)return false;
 if(y>=430){if(page==MSG_EDIT){memset(msgEdit,0,sizeof(msgEdit));go(msgEditBack);}else if(page==MSG_BROKER){memset(&msgBroker,0,sizeof(msgBroker));go(MSG_CFG);}else if(page==MSG_CFG||page==MSG_COMPOSE||page==MSG_DETAIL||page==MSG_CLEAR)go(MESSAGES);else go(DESKTOP_MENU);return true;}
 if(page==MESSAGES){if(y>=79&&y<121){if(x<240){msg("");go(MSG_COMPOSE);}else{msg("");go(MSG_CFG);}}else if(y>=130&&y<362){if(W4BMsg::item(msgPage*4+(y-130)/58,msgSelected))go(MSG_DETAIL);}else if(y>=370&&y<414){if(x<160&&msgPage)msgPage--;else if(x>=320&&msgPage<3)msgPage++;else if(x>=160&&x<320)go(MSG_CLEAR);full=true;}return true;}
 if(page==MSG_DETAIL){if(msgSelected.status==W4BMsg::RECEIVED&&x>=292&&y>=372&&y<417){strlcpy(msgTo,msgSelected.peer,sizeof(msgTo));msg("");go(MSG_COMPOSE);}return true;}
 if(page==MSG_CLEAR){if(y>=215&&y<275){W4BMsg::clear();msgPage=0;go(MESSAGES);}return true;}
 if(page==MSG_CFG){int i=(y-56)/50;if(y>=56&&y<356&&i<6){auto c=W4BMsg::config();switch(i){case 0:c.enabled^=1;break;case 1:c.ip^=1;break;case 2:c.monitor^=1;break;case 3:c.alert^=1;break;case 4:editMessage(2,MSG_CFG,c.node,16);return true;case 5:editMessage(3,MSG_CFG,c.group,16);return true;}msg(W4BMsg::save(c)?"Guardado":"No se pudo guardar");full=true;}else if(y>=361&&y<403)openBroker();return true;}
 if(page==MSG_COMPOSE){if(y>=62&&y<116)editMessage(0,MSG_COMPOSE,msgTo,16);else if((y>=127&&y<250)||(y>=301&&y<356&&x<240))editMessage(1,MSG_COMPOSE,msgBody,120);else if(y>=301&&y<356){bool ok=W4BMsg::send(msgTo,msgBody);msg(ok?"Mensaje en cola":"Revise destino, texto, servicio o cola");if(ok){msgBody[0]=0;msgPage=0;go(MESSAGES);}else full=true;}return true;}
 if(page==MSG_BROKER){if(!brokerValid)return true;int i=(y-56)/50;if(y>=56&&y<306&&i<5){switch(i){case 0:msgBroker.enabled^=1;full=true;break;case 1:editMessage(4,MSG_BROKER,msgBroker.host,64);break;case 2:{char b[8];snprintf(b,sizeof(b),"%u",msgBroker.port);editMessage(5,MSG_BROKER,b,5);break;}case 3:editMessage(6,MSG_BROKER,msgBroker.user,48);break;case 4:editMessage(7,MSG_BROKER,msgBroker.password,64);break;}}else if(y>=318&&y<366){if(x<240){bool ok=W4BMsg::stageBroker(msgBroker);if(ok)brokerPending=true;msg(ok?"Guardado; reinicie en reposo":"Datos invalidos o radio ocupada");}else{bool ok=W4BMsg::cancelBroker();if(ok)brokerValid=W4BMsg::brokerConfig(msgBroker,brokerPending);msg(ok?"Pendiente cancelado":"Radio ocupada");}full=true;}return true;}
 if(page==MSG_EDIT){
  using namespace W4BKeyboard;bool numeric=msgField==5;char c=hit(numeric?Numeric:alphabet(keyMode),x,y);
  int ctl=numeric?numericControl(x,y):control(x,y);
  if(ctl==(numeric?2:4)){finishMsgEdit();return true;}
  if(!numeric&&ctl==0)c=Shift;else if(!numeric&&ctl==1){keyMode=toggleSymbols(keyMode);full=true;return true;}
  else if(ctl==(numeric?1:2))c=Delete;else if(ctl==(numeric?0:3))c=Clear;
  if(c==Shift){keyMode=toggleCase(keyMode);full=true;return true;}
  if(c==Delete){if(msgLen)msgEdit[--msgLen]=0;}
  else if(c==Clear){memset(msgEdit,0,sizeof(msgEdit));msgLen=0;}
  else if(c>=32&&msgLen<msgMax){msgEdit[msgLen++]=c;msgEdit[msgLen]=0;}else return true;
  msg("");drawMsgEditField();panel->flushRegion(12,54,456,88);return true;
 }
 return true;
}
void drawDesktopMenu(){header("Escritorio");back();const char* a[]={"Audio","Pulsadores","Apariencia","Clima","Nocturno","Desarrollo","Avisos","Utilidades","Mensajes"};for(int i=0;i<9;i++)button(12+(i%2)*232,56+(i/2)*72,224,64,a[i],i==8||(i==5&&W4BUI::flag(W4BUI::DEVELOPER)));}
void openPower(Page backPage){powerReturn=backPage;powerDraft=W4BPower::status().cal;msg("");go(POWER_CFG);}
void drawPowerPage(){
 using namespace W4BPower;
 header(liveTr("Bateria / energia","Battery / power","Akku / Energie"));back();
 auto p=status();char b[100],v[32];
 const char* input=!p.fresh?liveTr("Sin datos AXP2101","No AXP2101 data","Keine AXP2101 Daten"):p.raw.usb?"USB / VBUS":p.raw.present?liveTr("Bateria","Battery","Akku"):liveTr("Sin bateria","No battery","Kein Akku");
 menuCard(12,56,456,63,p.fresh?GREEN:AMBER);
 text(28,62,input,INK,2,428);
 if(p.fresh&&p.raw.present){
  if(p.raw.gauge>=0)snprintf(b,sizeof b,"AXP2101: %d%%  /  %s",p.raw.gauge,p.raw.usb?(p.raw.charge==4?liveTr("Carga completa","Charge done","Voll geladen"):p.raw.charge<=3?liveTr("Cargando","Charging","Laden"):liveTr("Sin carga","Not charging","Laedt nicht")):liveTr("En bateria","On battery","Akkubetrieb"));
  else snprintf(b,sizeof b,"AXP2101: --");
 }else snprintf(b,sizeof b,"%s",liveTr("Medicion no disponible","Measurement unavailable","Messung nicht verfuegbar"));
 text(28,93,b,MUTED,1,428);
 menuCard(12,125,456,58,CYAN);
 if(p.fresh&&measuredMv(p.raw)>=0)snprintf(b,sizeof b,"%d mV  /  %d mV",measuredMv(p.raw),correctedMv(p.raw,powerDraft));else strcpy(b,"-- / --");
 text(28,130,liveTr("Voltaje real / corregido (borrador)","Raw / corrected voltage (draft)","Roh / korrigiert (Entwurf)"),MUTED,1,430);
 text(28,152,b,CYAN,2,430);
 button(12,190,224,40,liveTr("MEDIDOR PMU","PMU GAUGE","PMU MESSER"),powerDraft.source==GAUGE,CARD2,1);
 button(244,190,224,40,liveTr("ESTIMAR POR V","VOLTAGE EST.","SPANNUNG"),powerDraft.source==VOLTAGE,CARD2,1);
 button(12,237,76,40,"-10",false,CARD2,1);button(392,237,76,40,"+10",false,CARD2,1);
 snprintf(b,sizeof b,"Offset %+d mV",powerDraft.offset);label(92,249,296,b,INK,2,true,true);
 snprintf(v,sizeof v,"%u mV",powerDraft.full);snprintf(b,sizeof b,"100%%: %s",v);
 text(16,285,b,MUTED,1,448);
 button(12,307,456,37,liveTr("CAPTURAR 100% (CARGA COMPLETA)","CAPTURE 100% (CHARGE DONE)","100% ERFASSEN (VOLL)"),false,CARD2,1);
 button(12,355,224,43,liveTr("GUARDAR","SAVE","SPEICHERN"),true);
 button(244,355,224,43,liveTr("RESTABLECER","DEFAULTS","STANDARD"),false,CARD2,1);
 text(14,409,message[0]?message:liveTr("Solo indicacion; no cambia la carga","Display only; charger unmodified","Nur Anzeige; Ladung unveraendert"),message[0]?AMBER:MUTED,1,450);
}
bool touchPower(int x,int y){
 using namespace W4BPower;if(page!=POWER_CFG)return false;
 if(y>=430){msg("");go(powerReturn);return true;}
 if(y>=190&&y<230){powerDraft.source=x<240?GAUGE:VOLTAGE;msg("");}
 else if(y>=237&&y<277){
  if(x<88)powerDraft.offset=std::max(-200,int(powerDraft.offset)-10);
  else if(x>=392)powerDraft.offset=std::min(200,int(powerDraft.offset)+10);
  msg("");
 }else if(y>=307&&y<344){
  auto p=status();uint16_t v;
  if(fullReference(p.raw,powerDraft,millis(),v)){powerDraft.full=v;msg(liveTr("Referencia lista. Guardar.","Reference ready. Save.","Referenz bereit. Speichern."));}
  else msg(liveTr("Requiere bateria con carga completa USB","Requires battery fully charged on USB","Akku muss voll am USB sein"));
 }else if(y>=355&&y<398){
  if(x<240){if(W4BPower::save(powerDraft))msg(liveTr("Calibracion guardada","Calibration saved","Kalibrierung gespeichert"));else msg(liveTr("Radio / OTA ocupada o NVS","Radio / OTA busy or NVS","Funk / OTA aktiv oder NVS"));}
  else{powerDraft=Calibration{};msg(liveTr("Valores por defecto. Guardar.","Defaults. Save to apply.","Standard. Speichern."));}
 }else return true;
 full=true;return true;
}
void drawVolume(int y,uint8_t v){
 char b[16];snprintf(b,sizeof b,"%u %%",v);
 button(12,y,52,36,"-",false,CARD2,2);button(416,y,52,36,"+",false,CARD2,2);
 panel->fillRoundRect(74,y,332,36,8,CARD2);panel->fillRoundRect(78,y+8,324,20,6,LINE);
 if(v)panel->fillRoundRect(78,y+8,std::max(1,int(v)*324/100),20,6,CYAN);
 label(76,y+9,328,b,INK,1,true);
}
void volumeTouch(int x){
 auto s=W4BUI::settings();if(x<64)s.volume=s.volume? s.volume-1:0;else if(x>=416)s.volume=std::min(100,int(s.volume)+1);else s.volume=std::max(0,std::min(100,(x-78)*100/324));
 if(!W4BUI::saveOptions(s))msg("NVS error");full=true;
}
void terminalHeaderLine(){
 auto c=getDmrCallInfo();char line[116];snprintf(line,sizeof line,"%s | %s | %s",mmdvmModeName(mmdvmActiveMode),linkedNow()?"LINK OK":"NO LINK",c.active?c.callsign.c_str():userCallsign.c_str());
 panel->fillRect(14,48,452,27,BG);text(18,52,line,CYAN,2,444);
}
void terminalDiag(){
 auto st=W4BTerminal::status();auto m=W4BTerminal::meter();char line[100];
 panel->fillRect(12,398,456,28,BG);
 snprintf(line,sizeof line,"RX %lu / MIC %lu / drop %lu / %lu us E%u",(unsigned long)st.played,(unsigned long)st.captured,(unsigned long)st.drops,(unsigned long)st.codecUs,st.error);
 text(18,400,line,MUTED,1,444);
 if(st.error)snprintf(line,sizeof line,"%s | RAM %lu K / bloque %lu K",W4BTerminal::errorText(st.error),(unsigned long)(st.txHeap/1024),(unsigned long)(st.txLargest/1024));
 else if(W4BUI::micStats().frames){auto d=W4BUI::micStats();snprintf(line,sizeof line,"MIC L/R %u/%u PICO %u/%u ADC%u",d.leftRms,d.rightRms,d.leftPeak,d.rightPeak,d.channel);}
 else if(st.held)snprintf(line,sizeof line,"TX fase %u | RAM %lu K / pila %lu B",st.txStage,(unsigned long)(st.txHeap/1024),(unsigned long)st.txStack);
 else snprintf(line,sizeof line,"PCM clip %lu (inicio) | %s",(unsigned long)m.inputClips,st.txAllowed?"Preparacion PTT":"RX");
 text(18,414,line,st.error?AMBER:MUTED,1,444);
}
void drawTerminal(){
 auto st=W4BTerminal::status();auto opt=W4BUI::settings();header("Radio Terminal");back();
 auto tr=[](const char*a,const char*b,const char*c){return W4BAdmin::tr({a,b,c});};
 button(204,9,124,34,"TX / DIAG",false,st.error?0x792B:CARD2,1);
 terminalHeaderLine();terminalMeter();
 const char*labels[]={"TERM","MON","PTT","AGC"};
 const bool opts[]={st.enabled,st.monitor,st.txAllowed,st.agc};
 for(int i=0;i<4;i++){char lab[20];snprintf(lab,sizeof lab,"%s %s",labels[i],opts[i]?"ON":"OFF");button(12+115*i,140,111,35,lab,opts[i],CARD2,1);}
 text(16,180,tr("VOLUMEN PARLANTE","SPEAKER VOLUME","LAUTSTAERKE"),MUTED,1,440);drawVolume(194,opt.volume);
 text(16,237,tr("GANANCIA MICROFONO","MIC GAIN","MIKROFON"),MUTED,1,440);drawVolume(251,st.gain);
 bool canTx=mmdvmActiveMode==MMDVM_MODE_YSF||mmdvmActiveMode==MMDVM_MODE_M17||mmdvmActiveMode==MMDVM_MODE_DSTAR||mmdvmActiveMode==MMDVM_MODE_P25||(mmdvmActiveMode==MMDVM_MODE_NXDN&&dmr2nxdnNxdnIdConfigured())||(mmdvmActiveMode==MMDVM_MODE_DMR&&dmrTerminalTarget());
 char line[96];const char*name=mmdvmActiveMode==MMDVM_MODE_YSF?(st.wide?"YSF VW / IMBE":"YSF DN / AMBE+2"):mmdvmActiveMode==MMDVM_MODE_M17?"M17 / Codec2":tr("RX local","Local RX","Lokaler RX");
 if(mmdvmActiveMode==MMDVM_MODE_DMR){snprintf(line,sizeof line,dmrTerminalTarget()?"DMR TS2 TG %lu":"DMR RX / LINK TG",(unsigned long)dmrTerminalTarget());name=line;}
 if(mmdvmActiveMode==MMDVM_MODE_NXDN)name=dmr2nxdnNxdnIdConfigured()?"NXDN / AMBE+2":"NXDN: configurar ID";
 if(mmdvmActiveMode==MMDVM_MODE_P25)name="P25 / IMBE";
 if(mmdvmActiveMode==MMDVM_MODE_DSTAR)name="D-STAR / AMBE";
 text(18,303,name,CYAN,1,146);
 const auto test=W4BUI::micTestState();const auto kind=W4BUI::micTestKind();
 const char* testNames[]={"PCM16","PCM8"};
 for(unsigned i=0;i<2;i++){bool active=W4BTerminal::localTest()&&unsigned(kind)==i;button(168+i*84,295,80,31,active?"STOP":testNames[i],active,CARD2,1);}
 if(mmdvmActiveMode==MMDVM_MODE_YSF)button(340,295,126,31,st.wide?"VW > DN":"DN > VW",false,CARD2,1);
 const char*ptt=W4BTerminal::localTest()?(test==1?tr("GRABANDO","RECORDING","AUFNAHME"):test==2?(kind==W4BUI::MicTestKind::PCM16?"PCM16 ADC1 > ADC2":tr("ESCUCHANDO - SIN TX","PLAYBACK - NO TX","WIEDERGABE - KEIN TX")):tr("CANCELANDO","STOPPING","STOPPT")):W4BTerminal::draining()?tr("FINALIZANDO TX","FINISHING TX","TX ENDET"):st.held?(st.onAir?tr("TX / SOLTAR","TX / RELEASE","TX / LOSLASSEN"):tr("PREPARANDO VOZ","PREPARING VOICE","SPRACHE STARTET")):!st.enabled?"TERMINAL OFF":!st.ready?tr("ESPERA / RAM","WAIT / RAM","WARTEN / RAM"):!st.txAllowed?tr("PTT DESHABILITADO","PTT DISABLED","PTT AUS"):st.error==5?tr("RAM BAJA / REINTENTAR","LOW RAM / RETRY","RAM KNAPP / ERNEUT"):!linkedNow()?tr("SIN ENLACE","NO LINK","KEIN LINK"):!canTx?tr("SOLO MONITOR","RX ONLY","NUR RX"):tr("MANTENER PTT","HOLD PTT","PTT HALTEN");
 button(12,340,456,56,ptt,st.held,st.held?0xA904:CARD2,2);terminalDiag();
}
void terminalInteropStats(){
 auto d=ysfLocalStats();char a[110];
 panel->fillRect(12,286,456,140,BG);
 snprintf(a,sizeof a,"YSF %lu | %s %s | DG-ID %02u", (unsigned long)d.reflector,d.wide?"VW":"DN",d.legacy?"LEGACY":"DIRECT",d.dgid);
 text(18,289,a,CYAN,1,444);
 snprintf(a,sizeof a,"TX OK %lu / %lu | UDP FAIL %lu",(unsigned long)d.sent,(unsigned long)d.attempts,(unsigned long)d.failed);
 text(18,310,a,d.failed?AMBER:GREEN,2,444);
 snprintf(a,sizeof a,"Voz %lu | Pad %lu | FEC %lu",(unsigned long)d.voice,(unsigned long)d.padded,(unsigned long)d.invalid);
 text(18,335,a,MUTED,1,444);
 snprintf(a,sizeof a,"Jitter >20 ms: %lu | max %lu ms",(unsigned long)d.late,(unsigned long)d.lateMax);text(18,354,a,MUTED,1,444);
 const char* reason=d.active?"TX":d.reason==1?"EOT":d.reason==2?"ABORT":d.reason==3?"STARVE":d.reason==4?"UDP FAIL":"--";
 snprintf(a,sizeof a,"Sesiones %lu | Estado %s",(unsigned long)d.calls,reason);text(18,374,a,INK,1,444);
 text(18,400,liveTr("Puente remoto: sin confirmacion","Remote bridge: not confirmed","Remote Bridge: unbestaetigt"),AMBER,1,444);
 if(message[0])text(18,414,message,AMBER,1,444);
}
void drawTerminalCfg(){
 using namespace W4BTerminal;auto v=interop();header(liveTr("TX / Diagnostico","TX / Diagnostics","TX / Diagnose"));back();
 button(12,61,456,43,v.legacy?"YSF: LEGACY":"YSF: DIRECT",!v.legacy,CARD2,2);
 text(16,110,liveTr("DG-ID (segun reflector)","DG-ID (reflector setting)","DG-ID (Reflektor)"),MUTED,1,440);
 char a[20];snprintf(a,sizeof a,"%02u",v.dgid);
 button(12,126,90,40,"-",false,CARD2,2);button(108,126,264,40,a,false,CARD2,2);button(378,126,90,40,"+",false,CARD2,2);
 button(12,179,456,42,v.txAgc?"TX AGC ON":"TX AGC OFF",v.txAgc,CARD2,2);
 const char*mic[]={"MIC AUTO","MIC ADC1","MIC ADC2"};button(12,233,456,42,mic[v.mic],false,CARD2,2);
 terminalInteropStats();
}
void drawAudioCfg(){using namespace W4BUI;header("Audio");back();auto s=settings();auto d=desktop();
 const W4BAdmin::L names[]={{"Audio habilitado","Audio enabled","Audio aktiv"},{"Toques","Touch sounds","Tastentoene"},{"Aviso de red","Network alert","Netzsignal"},{"Aviso RF","RF alert","HF-Signal"},{"Fin de llamada","End of call","Rufende"},{"Enlace digital","Link alert","Verbindung"},{"Grupo favorito","Favorite group","Favoriten-Gruppe"}};
 const uint32_t flags[]={0,TOUCH_TONE,NET_TONE,RF_TONE,END_TONE,LINK_TONE,FAV_TONE};
 for(int i=0;i<7;i++){int y=54+i*39;bool on=i==0?s.sound:bool(d.flags&flags[i]);menuCard(12,y,456,36);text(22,y+9,W4BAdmin::tr(names[i]),INK,1,275);button(310,y+3,150,30,on?"ON":"OFF",on,CARD2,1);}
 text(16,331,W4BAdmin::tr({"VOLUMEN DE AVISOS","ALERT VOLUME","SIGNAL-LAUTSTAERKE"}),MUTED,1,448);
 drawVolume(350,s.volume);
 button(12,390,224,34,W4BAdmin::tr({"PROBAR PARLANTE","TEST SPEAKER","LAUTSPRECHER TEST"}),true,CARD2,1);
 button(244,390,224,34,s.voice?W4BAdmin::tr({"AVISO: VOZ","ALERT: VOICE","SIGNAL: SPRACHE"}):W4BAdmin::tr({"AVISO: TONO","ALERT: TONE","SIGNAL: TON"}),true,CARD2,1);
 tag(188,10,138,stateName(state(SOUND)),state(SOUND)==LOW_MEMORY||state(SOUND)==ERROR?AMBER:CYAN);
}
void drawKeysCfg(){using namespace W4BUI;header("Pulsadores");back();auto s=settings();auto d=desktop();
 button(12,59,224,48,"BOOT / GPIO0",selectedKey==0);button(244,59,224,48,"KEY3 / EXIO4",selectedKey==1);
 for(int i=0;i<3;i++){int y=118+i*66;menuCard(12,y,456,60);text(22,y+18,i==0?"Pulsacion corta":i==1?"Doble pulsacion":"Pulsacion larga",INK,2,270);button(300,y+10,158,40,actionNames[d.keys[selectedKey*3+i]],true,CARD2,1);}
 button(12,326,456,48,selectedKey==1?(s.key3?"KEY3 HABILITADO":"KEY3 DESHABILITADO"):"BOOT: RECUPERACION 8 s PROTEGIDA",selectedKey==1&&s.key3,CARD2,1);text(18,391,"Toque una accion para cambiarla.",MUTED,1);
}
void drawAppear(){using namespace W4BUI;header("Apariencia");back();auto d=desktop();const char* palettes[]={"ORBITAL","CLASICO","NOCHE"},*fps[]={"ECONOMICA","EQUILIBRADA","FLUIDA"},*clocks[]={"DIGITAL","ANALOGICO","ORBITAL","ESTACION","INTELIGENTE"};
 const char* names[]={"Atlas / mapa","Paleta","Rendimiento","Salvapantallas","Mundo automatico","Volver al finalizar","Gestos","Historial geografico","Banderas de origen"};const char* val[]={"CONFIGURAR",palettes[d.palette],fps[d.frame],clocks[d.clock],flag(AUTO_WORLD)?"ON":"OFF",flag(RETURN_PAGE)?"ON":"OFF",flag(GESTURES)?"ON":"OFF",flag(HISTORY_MAP)?"ON":"OFF",flag(HIDE_FLAGS)?"OFF":"ON"};for(int i=0;i<9;i++){int y=56+i*40;menuCard(12,y,456,37);text(22,y+9,names[i],INK,2,280);button(310,y+3,150,31,val[i],i<4||strcmp(val[i],"OFF")!=0,CARD2,1);}
}
void drawGeo(){using namespace W4BUI;header("Atlas Solar");back();auto g=geoOptions();char hold[20];snprintf(hold,sizeof(hold),"%u s",RETURN_SECONDS[g.returnIndex]);const char*speed[]={"LENTA","NORMAL","RAPIDA"};
 const char*names[]={"Movimiento","Pais de reposo","Regreso","Transicion","Luz solar","Color protocolo"};
 const char*vals[]={globeMotionNames[g.motion],countryLabel(g.home),hold,speed[g.transition],settings().solar?"ON":"OFF",g.protocolColor?"ON":"OFF"};
 for(int i=0;i<6;i++){int y=56+i*50;menuCard(12,y,456,44);text(22,y+12,names[i],INK,2,280);button(310,y+5,150,34,vals[i],true,CARD2,1);}
 button(12,371,148,41,g.adaptive?"ADAPTAR ON":"ADAPTAR OFF",g.adaptive,CARD2,1);button(166,371,148,41,g.showCount?"CONTADOR ON":"CONTADOR OFF",g.showCount,CARD2,1);bool z=settings().region;button(320,371,148,41,z?"ZOOM AR ON":"ZOOM AR OFF",z,CARD2,1);
}
void drawCountries(){header("Pais de reposo");back();auto g=W4BUI::geoOptions();for(unsigned i=0;i<6;i++){unsigned k=countryPage*6+i;if(k>=COUNTRY_COUNT)break;auto&e=W4B_COUNTRY_ES[k];float a,b;bool supported=findCountryLatLon(e.iso,a,b);button(12,55+i*49,456,44,e.name,!strcmp(e.iso,g.home),supported?CARD2:CARD,1);}button(12,361,133,50,"ANTERIOR");button(172,361,136,50,"ARGENTINA");button(335,361,133,50,"SIGUIENTE");if(message[0])text(18,415,message,AMBER,1,440);}
void drawClimateCfg(){using namespace W4BUI;header("Clima");back();auto s=settings();auto d=desktop();char b[20];snprintf(b,sizeof(b),"%u min",WEATHER_PERIODS[d.weatherPeriod]);
 configRow(0,"Servicio",s.weather?"ON":"OFF",s.weather);configRow(1,"Ciudad",cities[s.city].name);configRow(2,"Frecuencia",b);configRow(3,"Origen",s.weatherPush?"PUSH LAN":"PULL");button(12,265,456,49,"ACTUALIZAR AHORA",true);
 text(20,331,weatherStatus(),CYAN,2,434);auto w=weather();if(w.valid&&w.city==s.city){char v[72];auto age=weatherAgeMinutes(w);if(age==UINT32_MAX)snprintf(v,sizeof(v),"%.1f C / Cache sin hora",w.temp);else snprintf(v,sizeof(v),"%.1f C / %s / %lu min",w.temp,w.fromFlash?"Cache":"Datos",(unsigned long)age);text(20,365,v,MUTED,1);}
 else text(20,365,"Sin cache de esta ciudad",MUTED,1);auto q=weatherDiagnostic();char diag[90];snprintf(diag,sizeof(diag),"HTTP %d TLS %d / RAM %lu K / bloque %lu K",q.http,q.tls,(unsigned long)q.ram/1024,(unsigned long)q.block/1024);text(20,395,diag,MUTED,1,440);
}
void drawNightCfg(){using namespace W4BUI;header("Nocturno");back();auto d=desktop();char a[20],b[20];snprintf(a,sizeof(a),"%02u:00",d.nightStart);snprintf(b,sizeof(b),"%02u:00",d.nightEnd);configRow(0,"Modo nocturno",flag(NIGHT)?"ON":"OFF",flag(NIGHT));configRow(1,"Desde",a);configRow(2,"Hasta",b);text(20,234,"Brillo reducido y avisos silenciados.",MUTED,1);text(20,269,nightNow()?"Horario activo":"Fuera del horario",CYAN,2);text(20,301,"El MMDVM no se apaga.",GREEN,1);}
void drawDevMenu(){using namespace W4BUI;header("Desarrollo");back();button(12,61,456,54,flag(DEVELOPER)?"MODO DEBUG ON":"HABILITAR DEBUG",flag(DEVELOPER));if(!flag(DEVELOPER)){text(20,136,"Registro ampliado y pausa de servicios.",MUTED,1);return;}
 button(12,127,224,62,"MODULOS");button(244,127,224,62,"TRAZABILIDAD");button(12,197,224,62,"HARDWARE");button(244,197,224,62,"AVISOS");
 button(12,267,456,52,"LABORATORIO LCD",true);
 char b[70];snprintf(b,sizeof(b),"RAM %u KiB / PSRAM %u KiB",(unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)/1024),(unsigned)(ESP.getFreePsram()/1024));text(18,335,b,CYAN,2);text(18,367,"MMDVM protegido. UART 115200.",GREEN,1);text(18,395,"Log: web /api/w4b-debug y Serie.",MUTED,1);}
void drawDbgModules(){using namespace W4BUI;header("Debug / modulos");back();for(int i=0;i<COUNT_MODULES;i++){int y=56+i*50;Module m=Module(i);menuCard(12,y,456,46);text(20,y+5,moduleNames[i],INK,2,210);text(20,y+27,runtimePaused(m)?"Pausa temporal":stateName(state(m)),MUTED,1,210);button(242,y+6,112,34,runtimePaused(m)?"SEGUIR":"PAUSA",runtimePaused(m),CARD2,1);button(359,y+6,102,34,m==BOOT?"-":"REINIC.",false,CARD2,1);}text(18,408,"Solo opcionales. Nucleo protegido.",GREEN,1);}
void drawTrace(){using namespace W4BUI;header("Trazabilidad");back();auto d=desktop();for(int i=0;i<TR_COUNT;i++)configRow(i,traceNames[i],levelNames[d.levels[i]],d.levels[i]!=TL_OFF);text(18,408,"UART 115200 / log autenticado",MUTED,1);}
void drawLcdLab(){
 header("Laboratorio LCD");back();char b[80];
 snprintf(b,sizeof(b),"PCLK %u MHz / DMA %u filas",waveshareLcdClockMHz(),waveshareLcdBounceLines());text(16,61,b,CYAN,2);
 for(int i=0;i<3;i++){snprintf(b,sizeof(b),"%d MHz",i+6);button(12+i*153,96,147,48,b,waveshareLcdClockMHz()==i+6);}
 auto t=waveshareLcdTrialSeconds();snprintf(b,sizeof(b),"%s",waveshareLcdStatus());text(16,155,b,INK,1,450);
 snprintf(b,sizeof(b),"Retorno %lu s / VSYNC ~%lu kHz",(unsigned long)t,(unsigned long)waveshareLcdMeasuredKHz());text(16,178,b,MUTED,1);
 button(12,205,224,48,"CONFIRMAR",t>0);button(244,205,224,48,"REPARAR LCD");
 button(12,261,456,48,"PATRONES LCD / TOUCH");
 bool confirm=restartDeadline&&int32_t(restartDeadline-millis())>0;
 button(12,319,456,48,confirm?"CONFIRMAR REINICIO":"REINICIAR EQUIPO",confirm,CARD2,2);
 text(18,381,"Confirmar guarda MHz. Seguro: 6 MHz.",MUTED,1);text(18,407,message,AMBER,1,440);
}
void drawHwTest(){using namespace W4BUI;header("Autodiagnostico");back();
 if(pattern){const uint16_t colors[]={0,0xf800,0x07e0,0x001f,0xffff};if(pattern==1){for(int i=0;i<5;i++)panel->fillRect(i*96,56,96,285,colors[i]);}else panel->fillRect(0,56,480,285,colors[pattern-2]);if(testX>=0&&testX<480&&testY>=56&&testY<340){panel->drawCircle(testX,testY,9,AMBER);char b[38];snprintf(b,sizeof(b),"Touch X%d Y%d",testX,testY);text(16,349,b,CYAN,1);}button(244,345,224,34,"SIGUIENTE PATRON",false,CARD2,1);button(12,384,456,40,"VOLVER A PRUEBAS");return;}
 button(12,60,224,49,"LCD / TOUCH");button(244,60,224,49,"PROBAR AUDIO");button(12,116,224,49,"CALIBRAR IMU");button(244,116,224,49,"REPARAR LCD");
 char b[90];snprintf(b,sizeof(b),"Codec: %s",audioStatus());text(18,185,b,CYAN,1);snprintf(b,sizeof(b),"RTC: %s / NTP: %s",localRtcValid()?"OK":"Sin datos",confirmedNtp()?"OK":"No");text(18,213,b,MUTED,1);snprintf(b,sizeof(b),"Modem: %s",modemPresent?modemFirmwareVersion.c_str():"No detectado");text(18,241,b,MUTED,1,440);
 snprintf(b,sizeof(b),"GT911: 0x%02X / IMU: %s",touchAddress,imuReady()?"Activa":"Reposo / OFF");text(18,269,b,MUTED,1);snprintf(b,sizeof(b),"BOOT: %s / KEY3: %s",keyPressed[0]?"PULSADO":"Libre",settings().key3?(keyPressed[1]?"PULSADO":"Libre"):"OFF");text(18,297,b,MUTED,1);snprintf(b,sizeof(b),"Wi-Fi RSSI: %ld dBm",WiFi.status()==WL_CONNECTED?WiFi.RSSI():0L);text(18,326,b,MUTED,1);button(12,350,456,35,liveTr("PRUEBA GEOGRAFICA","MAP TEST","KARTENTEST"),false,CARD2,1);text(18,389,message,AMBER,1);}
void drawNotices(){using namespace W4BUI;header("Avisos");back();Notice n[6];int count=notices(n,6);for(int i=0;i<count;i++){int y=55+i*60;menuCard(12,y,456,56);char b[38];snprintf(b,sizeof(b),"%s / hace %lu s",traceNames[n[i].source],(unsigned long)((millis()-n[i].ms)/1000));text(21,y+7,b,n[i].level<=TL_WARN?AMBER:CYAN,1);text(21,y+28,n[i].text,INK,2,433);}if(!count)centered(145,"Sin avisos",MUTED,2);}
void maiden(float lat,float lon,char* out){if(lat>=90||lat< -90||lon>=180||lon< -180){strcpy(out,"-");return;}float x=lon+180,y=lat+90;out[0]='A'+int(x/20);out[1]='A'+int(y/10);out[2]='0'+int(fmodf(x,20)/2);out[3]='0'+int(fmodf(y,10));out[4]='a'+int(fmodf(x,2)*12);out[5]='a'+int(fmodf(y,1)*24);out[6]=0;}
void drawUtils(){using namespace W4BUI;header("Utilidades");back();time_t t=time(nullptr);tm z{},l{};char b[80],a[12]="--:--",c[12]="--:--";if(t>=1700000000){gmtime_r(&t,&z);localtime_r(&t,&l);strftime(a,sizeof(a),"%H:%M",&z);strftime(c,sizeof(c),"%H:%M",&l);}tile(12,61,224,74,"UTC",a,CYAN);tile(244,61,224,74,"Hora local",c,CYAN);auto city=cities[settings().city];char loc[8];maiden(city.lat,city.lon,loc);text(18,157,city.name,INK,3);snprintf(b,sizeof(b),"Locator de ciudad: %s",loc);text(18,199,b,CYAN,2);text(18,239,"Ubicacion aproximada, no GPS.",MUTED,1);
 auto h=getDmrLastHeard();float lat=0,lon=0;const char* iso=nullptr;String origin=h.country;if(h.valid&&(!findCountryLatLon(origin,lat,lon,&iso))){origin=countryFromCallsign(h.callsign);findCountryLatLon(origin,lat,lon,&iso);}if(h.valid&&iso){float rad=0.0174532925f,dlat=(lat-city.lat)*rad,dlon=(lon-city.lon)*rad,aa=sinf(dlat/2)*sinf(dlat/2)+cosf(city.lat*rad)*cosf(lat*rad)*sinf(dlon/2)*sinf(dlon/2);float km=12742.f*asinf(sqrtf(std::max(0.f,std::min(1.f,aa))));float bearing=fmodf(atan2f(sinf(dlon)*cosf(lat*rad),cosf(city.lat*rad)*sinf(lat*rad)-sinf(city.lat*rad)*cosf(lat*rad)*cosf(dlon))/rad+360.f,360.f);
 snprintf(b,sizeof(b),"Ultimo pais: %.34s",origin.c_str());text(18,284,b,INK,2);snprintf(b,sizeof(b),"~ %.0f km / rumbo %.0f grados",km,bearing);text(18,322,b,CYAN,2);text(18,358,"Estimacion al centro del pais.",MUTED,1);}
}
void executeKey(uint8_t action){using namespace W4BUI;if(page==OTA||page==PASSWORD||page==CONNECTING||page==RESET_CONFIRM||page==PROFILES)return;
 if(page==HW_TEST){full=true;return;}if(backlightOff&&action!=ACT_LIGHT)setBacklight(false);
 switch(action){case ACT_NEXT:go(page==WORLD?RADIO:page==RADIO?ACTIVITY:WORLD);break;case ACT_WORLD:go(WORLD);break;case ACT_RADIO:go(RADIO);break;case ACT_ACTIVITY:go(ACTIVITY);break;case ACT_CLOCK:autoClock=false;go(CLOCK_VIEW);break;case ACT_MUTE:keyMuted=!keyMuted;msg(keyMuted?"Avisos silenciados":"Avisos activos");event(TR_AUDIO,TL_INFO,keyMuted?"Silencio por pulsador":"Avisos por pulsador");break;case ACT_LIGHT:setBacklight(!backlightOff);break;case ACT_THEME:go(WORLD);break;case ACT_FOCUS:manualHome=!manualHome;manualSpin=false;manualPanAt=0;worldKey[0]=0;go(WORLD);break;default:break;}full=true;
}
bool touchDesktop(Page p,int x,int y){using namespace W4BUI;auto d=desktop();auto s=settings();int i=(y-56)/50;bool row=y>=56&&i<7;
 if(p==DESKTOP_MENU&&y>=56&&y<416){int at=(y-56)/72*2+(x>=244);const Page ps[]={AUDIO_CFG,KEYS_CFG,APPEAR,CLIMATE_CFG,NIGHT_CFG,DEV_MENU,NOTICES,UTILS,MESSAGES};if(at<9){if(ps[at]==NOTICES)noticeReturn=DESKTOP_MENU;go(ps[at]);}return true;}
 if(p==AUDIO_CFG){
  if(y>=54&&y<327){i=(y-54)/39;if(i<7&&(y-54)%39<36){if(i==0)setModule(SOUND,!s.sound);else{const uint32_t f[]={0,TOUCH_TONE,NET_TONE,RF_TONE,END_TONE,LINK_TONE,FAV_TONE};d.flags^=f[i];saveDesktop(d);}}}
  else if(y>=350&&y<386){volumeTouch(x);}
  else if(y>=390&&y<424){if(x<240){requestAudioTest();event(TR_AUDIO,TL_INFO,"Prueba de parlante solicitada");}else{s.voice=!s.voice;saveOptions(s);}}
  full=true;return true;
 }
 if(p==KEYS_CFG){if(y>=59&&y<=107)selectedKey=x>=244;else if(y>=118&&y<316){int k=selectedKey*3+(y-118)/66;d.keys[k]=(d.keys[k]+1)%ACT_COUNT;saveDesktop(d);}else if(y>=326&&y<374&&selectedKey==1){s.key3=!s.key3;saveOptions(s);}full=true;return true;}
 if(p==APPEAR){i=(y-56)/40;if(y>=56&&i<9){switch(i){case 0:go(GEO_CFG);return true;case 1:d.palette=(d.palette+1)%3;break;case 2:d.frame=(d.frame+1)%3;break;case 3:d.clock=(d.clock+1)%5;break;case 4:d.flags^=AUTO_WORLD;break;case 5:d.flags^=RETURN_PAGE;break;case 6:d.flags^=GESTURES;break;case 7:d.flags^=HISTORY_MAP;break;case 8:d.flags^=HIDE_FLAGS;break;}saveDesktop(d);}full=true;return true;}
 if(p==GEO_CFG){
  auto g=geoOptions();if(y>=56&&y<356){i=(y-56)/50;switch(i){
  case 0:g.motion=(g.motion+1)%MOTION_COUNT;manualHome=manualSpin=false;manualPanAt=0;break;
  case 1:message[0]=0;countryPage=0;for(unsigned k=0;k<COUNTRY_COUNT;k++)if(!strcmp(g.home,W4B_COUNTRY_ES[k].iso))countryPage=k/6;go(COUNTRIES);return true;
  case 2:g.returnIndex=(g.returnIndex+1)%6;break;case 3:g.transition=(g.transition+1)%3;break;
  case 4:setModule(SOLAR,!s.solar);worldKey[0]=0;full=true;return true;
  case 5:g.protocolColor=!g.protocolColor;break;}
  }else if(y>=371&&y<412){if(x<160)g.adaptive=!g.adaptive;else if(x<320)g.showCount=!g.showCount;else{s.region=!s.region;saveOptions(s);worldKey[0]=0;full=true;return true;}}else return true;
  if(!saveGeoOptions(g))msg("No se pudo guardar");worldKey[0]=0;full=true;return true;
 }
 if(p==COUNTRIES){auto g=geoOptions();if(y>=55&&y<349){unsigned k=countryPage*6+(y-55)/49;if(k<COUNTRY_COUNT){float a,b;auto iso=W4B_COUNTRY_ES[k].iso;if(findCountryLatLon(iso,a,b)){strlcpy(g.home,iso,3);if(saveGeoOptions(g))go(GEO_CFG);else msg("No se pudo guardar");}else msg("Pais sin mapa");}}else if(y>=361&&y<411){if(x<145&&countryPage)countryPage--;else if(x>=335&&countryPage<(COUNTRY_COUNT-1)/6)countryPage++;else if(x>=172&&x<308){strcpy(g.home,"AR");if(saveGeoOptions(g))go(GEO_CFG);}}full=true;return true;}
 if(p==CLIMATE_CFG){if(row&&i==0)setModule(WEATHER,!s.weather);else if(row&&i==1){cityPage=s.city/6;cityReturn=CLIMATE_CFG;go(CITIES);return true;}else if(row&&i==2){d.weatherPeriod=(d.weatherPeriod+1)%4;saveDesktop(d);requestWeatherRefresh();}else if(row&&i==3){s.weatherPush=!s.weatherPush;saveOptions(s);requestWeatherRefresh();}else if(y>=265&&y<314)requestWeatherRefresh();full=true;return true;}
 if(p==NIGHT_CFG){if(row&&i==0)d.flags^=NIGHT;else if(row&&i==1)d.nightStart=(d.nightStart+1)%24;else if(row&&i==2)d.nightEnd=(d.nightEnd+1)%24;saveDesktop(d);brightness();full=true;return true;}
 if(p==DEV_MENU){if(y>=61&&y<=115){d.flags^=DEVELOPER;saveDesktop(d);}else if(flag(DEVELOPER)&&y>=127&&y<190)go(x<240?DBG_MODULES:DBG_TRACE);else if(flag(DEVELOPER)&&y>=197&&y<259){if(x<240){pattern=0;go(HW_TEST);}else{noticeReturn=DEV_MENU;go(NOTICES);}}else if(flag(DEVELOPER)&&y>=267&&y<319){message[0]=0;go(LCD_LAB);}full=true;return true;}
 if(p==LCD_LAB){if(!flag(DEVELOPER)){go(DEV_MENU);return true;}if(y>=96&&y<144){if(!requestWaveshareLcdClock(6+std::min(2,std::max(0,(x-12)/153))))msg("Espere radio / OTA en reposo");}else if(y>=205&&y<253){if(x<240){if(!confirmWaveshareLcdClock())msg("Sin prueba o radio ocupada");}else requestWaveshareLcdRepair();}else if(y>=261&&y<309){pattern=1;testX=testY=-1;go(HW_TEST);}else if(y>=319&&y<367){if(!waveshareCanRestart()){restartDeadline=0;msg("Radio u OTA activas");}else if(restartDeadline&&int32_t(restartDeadline-millis())>0){restartDeadline=0;delay(180);if(waveshareCanRestart())ESP.restart();else msg("Reinicio cancelado");}else restartDeadline=millis()+8000;}full=true;return true;}
 if(p==DBG_MODULES){if(flag(DEVELOPER)&&row){Module m=Module(i);if(x>=359)restartModule(m);else if(x>=242)setRuntimePause(m,!runtimePaused(m));}full=true;return true;}
 if(p==DBG_TRACE){if(flag(DEVELOPER)&&row){d.levels[i]=(d.levels[i]+1)%6;saveDesktop(d);}full=true;return true;}
 if(p==HW_TEST){if(pattern){if(y>=384)pattern=0;else if(y>=345&&x>=244){pattern=pattern%6+1;testX=testY=-1;}else{testX=x;testY=y;}}else if(y>=60&&y<110){if(x<240){pattern=1;testX=testY=-1;}else{requestAudioTest();msg(s.sound?"Prueba solicitada":"Habilitar Audio");}}else if(y>=116&&y<165){if(x<240){requestCalibration();msg("Calibrar al volver a Mundo");}else requestWaveshareLcdRepair();}else if(y>=350&&y<385&&flag(DEVELOPER)){go(MAP_TEST);return true;}full=true;return true;}
 if(p==NOTICES||p==UTILS)return true;return false;
}

// The YSF network loop runs only in YSF and bridges with a YSF destination.
bool touchYsfModeActive(){
 if(mmdvmModeSwitching())return false;
 switch(mmdvmActiveMode){case MMDVM_MODE_YSF:case MMDVM_MODE_DMR2YSF:case MMDVM_MODE_NXDN2YSF:case MMDVM_MODE_P252YSF:return true;default:return false;}
}
bool touchYsfSavedManual(){return ysfSettings.net==YSF_NET_YSF&&ysfSettings.reflId==0;}
bool touchYsfModeSwitching(){return mmdvmModeSwitching();}
bool touchYsfActivate(){return waveshareCanRestart()&&!mmdvmModeSwitching()&&mmdvmRequestMode(MMDVM_MODE_YSF,"W4B touch YSF link");}
int touchYsfTargetState(uint32_t id,const char*host,uint16_t port){
 if(!touchYsfModeActive())return -2;
 if(ysfSettings.net!=YSF_NET_YSF||ysfSettings.reflId!=id||ysfSettings.reflPort!=port||strncmp(ysfSettings.reflHost,host,sizeof(ysfSettings.reflHost)))return -1;
 return int(ysfLinkState());
}
#include "src/display/w4b_touch_menu.inc"
void touch(int x,int y){
 if(touchPower(x,y))return;
 if(page==STYLE_PICK){go(GEO_CFG);return;}
 if(page==MAP_TEST){
  if(y>=430){go(HW_TEST);return;}
  if(y>=62&&y<62+4*75&&!liveCall&&!W4BUI::radioBusy()){unsigned i=unsigned(y-62)/75*2+(x>=240);if(i<8){demo=i;worldKey[0]=0;manualHome=manualSpin=false;go(WORLD);}}return;
 }
 if(livePage(page)&&y>=50&&y<83){go(Page(LIVE_STATUS+std::min(3,std::max(0,(x-12)/115))));return;}
 if(page==TERMINAL_CFG){
  if(y>=430){go(TERMINAL);return;}
  auto v=W4BTerminal::interop();bool changed=true;
  if(y>=61&&y<104)v.legacy=!v.legacy;
  else if(y>=126&&y<166){if(x<102)v.dgid=(v.dgid+99)%100;else if(x>=378)v.dgid=(v.dgid+1)%100;else v.dgid=0;}
  else if(y>=179&&y<221)v.txAgc=!v.txAgc;
  else if(y>=233&&y<275)v.mic=(v.mic+1)%3;
  else changed=false;
  if(changed){if(!W4BTerminal::setInterop(v))msg("Radio / OTA / NVS");else msg("");full=true;}return;
 }
 if(page==TERMINAL&&y<430){
  if(y>=9&&y<43&&x>=204&&x<328){if(!W4BUI::radioBusy()&&!W4BTerminal::localTest()){msg("");go(TERMINAL_CFG);}return;}
  auto st=W4BTerminal::status();
  if(y>=140&&y<175){int row=std::min(3,std::max(0,(x-12)/115));bool e=st.enabled,m=st.monitor,t=st.txAllowed;
   if(row==3){if(!W4BTerminal::setAgc(!st.agc))msg("PTT / OTA / NVS");}
   else{if(row==0)e=!e;else if(row==1)m=!m;else t=!t;if(!W4BTerminal::configure(e,m,t))msg("Radio ocupada / NVS error");}full=true;
  }else if(y>=194&&y<230)volumeTouch(x);
  else if(y>=251&&y<287){int g=st.gain;if(x<64)g--;else if(x>=416)g++;else g=(x-78)*100/324;
   W4BTerminal::audioOptions(std::max(0,std::min(100,g)),st.wide);full=true;}
  else if(y>=295&&y<326&&x>=168&&x<336){
   if(W4BTerminal::localTest())W4BUI::cancelMicTest();else W4BUI::requestMicTest(static_cast<W4BUI::MicTestKind>((x-168)/84));full=true;
  }else if(y>=295&&y<326&&x>=340&&mmdvmActiveMode==MMDVM_MODE_YSF&&!W4BTerminal::localTest()){W4BTerminal::audioOptions(st.gain,!st.wide);full=true;}
  return;
 }
 if(TouchAdmin::tap(x,y))return;
 if(livePage(page)&&y>=430){go(WORLD);return;}
 if(page==OTA)return;
 if(touchMessage(x,y))return;
 if(page==CLOCK_VIEW){autoClock=false;go(WORLD);return;}
 if(page==ABOUT&&y<430)return;
 if(page==RADIO||page==SYSTEM||page==WORLD){
  if(y>=430){nav(x);return;}
  if(page==WORLD){
   if(y>=48&&y<94){if(y>=75)TouchAdmin::quickFrequency(WORLD);else if(mmdvmActiveMode==MMDVM_MODE_YSF||mmdvmActiveMode==MMDVM_MODE_DMR2YSF||mmdvmActiveMode==MMDVM_MODE_NXDN2YSF||mmdvmActiveMode==MMDVM_MODE_P252YSF)TouchAdmin::quickReflector(WORLD);else go(ADMIN_HOME);}
   else if(y>=5&&y<=43&&x>=334){openPower(WORLD);}
   else if(y>=5&&y<=43&&x>=200&&x<330){go(W4BTerminal::status().enabled?TERMINAL:LIVE_STATUS);}
   else if(!globe&&y>=235&&y<=283&&x>=117&&x<=363){if(!W4BUI::settings().globe){if(!W4BUI::setModule(W4BUI::GLOBE,true))msg("No se pudo guardar");}W4BUI::resumeGlobeRecovery();lastGlobeAttempt=0;full=true;}
   else if(globe&&globe->ready()){
    using namespace W4BUI;auto t=mapTap(x,y);
    if(t==TAP_HOME){manualSpin=false;manualHome=true;manualPanAt=0;worldKey[0]=0;}
    else if(t!=TAP_NONE){manualSpin=manualHome=false;manualPanAt=millis();worldKey[0]=0;
     globe->pan(t==TAP_UP?25.f:t==TAP_DOWN?-25.f:0.f,t==TAP_LEFT?-35.f:t==TAP_RIGHT?35.f:0.f);}
   }return;
  }
  if(page==RADIO&&y>=293&&y<363){TouchAdmin::quickFrequency(RADIO);return;}
  if(page==RADIO&&x>=276&&y>=373&&y<=418){message[0]=0;go(MODE_SELECT);return;}
  if(page==RADIO&&x>=344&&y>=243&&y<=276){auto h=getDmrLastHeard();if(h.valid&&h.mode==MMDVM_MODE_DMR&&!W4BUI::radioBusy()){W4BUI::toggleFavoriteTg(h.talkgroup);full=true;}return;}
  if(page==SYSTEM){
   if(y>=92&&y<=140){msg("");go(ADMIN_HOME);}
   else if(y>=147&&y<=195)go(x<240?MODULES:DESKTOP_MENU);
   else if(y>=202&&y<=250){if(x<240)go(DIAG);else{msg("");go(OPTIONS);}}
   else if(y>=257&&y<=305){if(x<240)requestWaveshareLcdRepair();else {autoClock=false;go(CLOCK_VIEW);}}
   else if(y>=312&&y<=360){if(x<240)go(ACTIVITY);else go(ABOUT);}
   else if(y>=367&&y<=415){if(x<240){msg("");go(PROFILES);}else go(RESET_CONFIRM);}
  }return;
 }
 if(y>=430){if(page==COUNTRIES)go(GEO_CFG);else if(page==GEO_CFG)go(APPEAR);else if(page==MODE_SELECT)go(RADIO);else if(page==DESKTOP_MENU)go(SYSTEM);else if(page==AUDIO_CFG||page==KEYS_CFG||page==APPEAR||page==CLIMATE_CFG||page==DEV_MENU||page==NIGHT_CFG||page==UTILS)go(DESKTOP_MENU);else if(page==DBG_MODULES||page==DBG_TRACE||page==HW_TEST||page==LCD_LAB)go(DEV_MENU);else if(page==NOTICES)go(noticeReturn);else if(page==CITIES)go(cityReturn);else if(page==WIFI){nav(x);return;}else if(page==PASSWORD){erasePassword();go(SCAN);}else if(page==SCAN||page==CONNECTING)go(WIFI);else if(page==CITIES||page==ADVANCED)go(OPTIONS);else if(page==QR_VIEW)go(WIFI);else go(SYSTEM);return;}
 if(page==MODE_SELECT){
   int selected=-1;for(unsigned i=0;i<sizeof(SELECT_MODES);i++){int yy=80+(i/2)*42;if(y>=yy&&y<yy+38&&((x<240)==(i%2==0)))selected=SELECT_MODES[i];}
   if(y>=394&&y<424&&x<140)selected=MMDVM_MODE_NONE;
   if(selected>=0){if(W4BUI::radioBusy()||W4BOta::state()!=W4BOta::Idle)msg("Espere radio / OTA en reposo");else if(!mmdvmRequestMode(selected,"W4B touch"))msg(mmdvmCoreStats.lastSwitchError[0]?mmdvmCoreStats.lastSwitchError:"Modo no disponible");else msg("Solicitud de cambio");full=true;}return;
 }
 if(touchDesktop(page,x,y))return;
 if(page==MODULES){
  using namespace W4BUI;auto s=settings();
  if(y>=56&&y<56+COUNT_MODULES*40){unsigned i=(y-56)/40;if(!setModule(Module(i),!enabled(Module(i),s)))msg("No se pudo guardar");else msg("");full=true;}
  else if(y>=56+COUNT_MODULES*40&&y<56+(COUNT_MODULES+1)*40){if(x>=350){auto c=W4BMsg::config();c.enabled^=1;msg(W4BMsg::save(c)?"Guardado":"Espere radio / OTA o revise PSRAM");full=true;}else{msg("");go(MSG_CFG);}}
  else if(y>=385&&y<=419){if(x<240){if(!disableAll())msg("Espere radio en reposo");full=true;}else{msg("");go(OPTIONS);}}
  return;
 }
 if(page==OPTIONS){
  using namespace W4BUI;auto s=settings();bool change=true;
  if(y>=58&&y<=106){go(GEO_CFG);return;}
  else if(y>=113&&y<=161)s.delayIndex=(s.delayIndex+1)%IDLE_COUNT;
  else if(y>=168&&y<=216){cityPage=s.city/6;cityReturn=OPTIONS;go(CITIES);return;}
  else if(y>=223&&y<=271){if(x<325)s.voice=!s.voice;else {go(AUDIO_CFG);return;}}
  else if(y>=278&&y<=326){if(x<250)s.invertX=!s.invertX;else if(x<358)s.invertY=!s.invertY;else {requestCalibration();msg("Calibracion solicitada");change=false;}}
  else if(y>=382&&y<=418){go(x<240?MODULES:ADVANCED);return;}else change=false;
  if(change&&!saveOptions(s))msg("No se pudo guardar");full=true;return;
 }
 if(page==ADVANCED){auto s=W4BUI::settings();int i=(y-57)/51;if(y>=57&&i<7){switch(i){case 0:go(GEO_CFG);return;case 1:s.chime=!s.chime;break;case 2:s.screenOff=!s.screenOff;break;case 3:s.key3=!s.key3;break;case 4:s.rotation=(s.rotation+1)%4;break;case 5:s.weatherPush=!s.weatherPush;break;case 6:s.telemetry=!s.telemetry;break;}W4BUI::saveOptions(s);worldKey[0]=0;full=true;}return;}
 if(page==QR_VIEW){if(y>=389&&y<=423)requestScan();return;}
 if(page==PROFILES){if(y>=57&&y<373){int i=(y-57)/79;if((y-57)%79>=30){if(x<240){char n[25];snprintf(n,sizeof(n),"Perfil %u",i+1);msg(W4BUI::captureProfile(i,n)?"Guardado":"Radio ocupada o error");profileSelected=255;}else if(profileSelected==i){msg(W4BUI::queueProfile(i)?"Reinicio al quedar libre":"No disponible / radio activa");profileSelected=255;}else profileSelected=i;full=true;}}return;}
 if(page==CITIES){using namespace W4BUI;auto s=settings();if(y>=55&&y<355){int n=cityPage*6+(y-55)/50;if(n<cityCount){s.city=n;saveOptions(s);go(cityReturn);}}
  else if(y>=369&&y<=415){if(x<240&&cityPage)cityPage--;else if(x>=240&&(cityPage+1)*6<cityCount)cityPage++;full=true;}return;}
 if(page==WIFI){
  if(softAPActive&&x>=362&&y>=146&&y<=178){go(QR_VIEW);return;}if(y>=199&&y<=261){requestScan();}
  else if(y>=270&&y<=327){if(wifiRequestManualAP(true))msg("AP manual solicitado");else msg("Wi-Fi ocupado");}
  else if(y>=335&&y<=392){if(wifiRequestManualAP(false))msg("Solicitud de reconexion");else msg("Wi-Fi ocupado");}
 }
 else if(page==SCAN){
  auto st=wifiLocalScanState();if(st==SCAN_QUEUED||st==SCAN_RUNNING)return;
  if(!netCount&&y>=145&&y<203){requestScan();return;}
  if(y>=54&&y<359){int i=scrollPage*5+(y-54)/61;if(i<netCount){strlcpy(selectedSsid,networks[i].ssid,sizeof(selectedSsid));secure=networks[i].secure;erasePassword();keyMode=0;msg("");go(PASSWORD);}}
  else if(y>=365&&y<=413){if(x<160&&scrollPage){scrollPage--;full=true;}else if(x>=160&&x<320)requestScan();else if(x>=320&&(scrollPage+1)*5<netCount){scrollPage++;full=true;}}
 }
 else if(page==PASSWORD){
  using namespace W4BKeyboard;char c=hit(alphabet(keyMode),x,y);int ctl=control(x,y);
  if(ctl==4){connectSelected();return;}
  if(ctl==0)c=Shift;else if(ctl==1){keyMode=toggleSymbols(keyMode);full=true;return;}
  else if(ctl==2)c=Delete;else if(ctl==3){showPassword=!showPassword;full=true;return;}
  if(c==Shift){keyMode=toggleCase(keyMode);full=true;return;}
  if(c==Delete){if(passLen)password[--passLen]=0;}
  else if(c>=32&&passLen<64){password[passLen++]=c;password[passLen]=0;}else return;
  msg("");passwordField();panel->flushRegion(12,83,456,64);
 }
 else if(page==RESET_CONFIRM&&y>=263&&y<=331){
   if(W4BOta::state()!=W4BOta::Idle||dmrCallOnAir()){text(18,354,"Radio u OTA activa. Espere.",AMBER);return;}
   erasePassword();factoryResetMarker=FACTORY_RESET_MAGIC;addLogMessage("[W4B Desktop] Factory reset solicitado por pantalla");delay(200);ESP.restart();
 }
}
void drawPage(){
 if(TouchAdmin::isPage(page)){TouchAdmin::draw();panel->flush();full=false;return;}
 switch(page){case LIVE_STATUS:case LIVE_NETWORK:case LIVE_RADIO:case LIVE_MODEM:drawLive();break;case STYLE_PICK:drawGeo();break;case POWER_CFG:drawPowerPage();break;case MAP_TEST:{header(liveTr("Prueba geografica","Map test","Kartentest"));back();const char*names[]={"Argentina","Espana","Alemania","Japon","Brasil","USA","Cordoba","Mendoza"};for(int i=0;i<8;i++)button(12+(i%2)*232,62+(i/2)*75,224,58,names[i]);text(18,380,"Datos de prueba, no llamadas reales.",MUTED,1,445);break;}case TERMINAL:drawTerminal();break;case TERMINAL_CFG:drawTerminalCfg();break;case RADIO:lastStatus[0]=0;drawRadio();radioStatus();break;case SYSTEM:drawSystem();break;case DIAG:drawDiag();break;case MODULES:drawModules();break;case OPTIONS:drawOptions();break;case CITIES:drawCities();break;case WORLD:drawWorld();break;case CLOCK_VIEW:drawClock();break;case WIFI:drawWifi();wifiStatus();break;case SCAN:drawScan();break;case PASSWORD:drawPassword();break;case CONNECTING:drawConnecting();break;case RESET_CONFIRM:drawReset();break;case OTA:drawOta();break;case ABOUT:drawAbout();break;case ACTIVITY:drawActivity();break;case ADVANCED:drawAdvanced();break;case QR_VIEW:drawQr();break;case PROFILES:drawProfiles();break;case DESKTOP_MENU:drawDesktopMenu();break;case AUDIO_CFG:drawAudioCfg();break;case KEYS_CFG:drawKeysCfg();break;case APPEAR:drawAppear();break;case GEO_CFG:drawGeo();break;case COUNTRIES:drawCountries();break;case CLIMATE_CFG:drawClimateCfg();break;case DEV_MENU:drawDevMenu();break;case DBG_MODULES:drawDbgModules();break;case DBG_TRACE:drawTrace();break;case HW_TEST:drawHwTest();break;case LCD_LAB:drawLcdLab();break;case MODE_SELECT:drawModeSelect();break;case NOTICES:drawNotices();break;case UTILS:drawUtils();break;case NIGHT_CFG:drawNightCfg();break;case MESSAGES:drawMessages();break;case MSG_CFG:drawMsgCfg();break;case MSG_COMPOSE:drawMsgCompose();break;case MSG_EDIT:drawMsgEdit();break;case MSG_DETAIL:drawMsgDetail();break;case MSG_BROKER:drawMsgBroker();break;case MSG_CLEAR:header("Borrar mensajes");back();centered(132,"Borrar historial y cola?",AMBER,2);button(12,215,456,60,"CONFIRMAR",false,0x792B);break;}
 panel->flush();full=false;
}
void displayTask(void*){
 digitalWrite(BL,BL_OFF);pinMode(BL,OUTPUT);digitalWrite(BL,BL_OFF);
 if(!psramFound()||!Wire.begin(W4B::SDA,W4B::SCL,400000)||!probe(EXPANDER)){addLogMessage("[W4B Desktop] LCD no disponible; web sigue activa");lcdWorker=false;vTaskDelete(nullptr);return;}
 io=new(std::nothrow) Arduino_XCA9554SWSPI(LCD_RST,LCD_CS,LCD_SCK,LCD_SDA,&Wire,EXPANDER);
 auto bootGeo=W4BUI::geoOptions();uint8_t bootMHz=W4BUI::globeRecoveryHeld()?6:bootGeo.lcdMHz;lcdMHz.store(bootMHz);lcdBaseline.store(bootMHz);
 size_t bounce=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA)>=16000?WIDTH*5:0;
 rgb=new(std::nothrow) Arduino_ESP32RGBPanel(DE,VSYNC,HSYNC,PCLK,R0,R1,R2,R3,R4,G0,G1,G2,G3,G4,G5,W4B::B0,W4B::B1,W4B::B2,W4B::B3,W4B::B4,1,10,8,50,1,10,8,20,0,bootMHz*1000000UL,false,0,0,bounce);
 if(!io||!rgb){addLogMessage("[W4B Desktop] Sin memoria LCD");lcdWorker=false;vTaskDelete(nullptr);return;}
 panel=new(std::nothrow) Arduino_RGB_Display(WIDTH,HEIGHT,rgb,0,false,io,GFX_NOT_DEFINED,st7701_type1_init_operations,sizeof(st7701_type1_init_operations));
 if(!panel||!panel->begin()){addLogMessage("[W4B Desktop] Error ST7701; web disponible");if(rgb->releaseForOta())lcdWorker=false;vTaskDelete(nullptr);return;}
 lcdBounce.store(rgb->actualBounce()/WIDTH);bool vsyncObserved=rgb->observeVsync();uint32_t syncAt=millis(),syncBase=rgb->vsyncCounter;panel->setTextWrap(false);initTouch();W4BUI::beginLocalHardware(io);displayRot=W4BUI::settings().rotation;panel->setRotation(displayRot);bootLogo();bool splash=W4BUI::settings().boot;uint32_t splashAt=millis();
 W4BUI::setForeground(splash?W4BUI::VIEW_MENU:W4BUI::VIEW_WORLD);
 if(!splash){serviceGlobe(false);drawPage();}digitalWrite(BL,BL_ON);lastActivity=millis();optionsStamp=W4BUI::settingStamp();displayReady.store(true);
 addLogMessage("[W4B Desktop] LCD listo: framebuffer unico 450 KiB PSRAM, DMA "+String(rgb->actualBounce()/480)+" lineas");
 uint32_t tick=0;Page returnPage=WORLD;
 for(;;){
  uint32_t now=millis();int ota=W4BOta::state();
  bool active=ota!=W4BOta::Idle;
  // Hotspot/network tasks keep running during the branded splash. OTA always preempts.
  if(splash){
   if(!active&&now-splashAt<BOOT_LOGO_MS){W4BUI::serviceLocalHardware();vTaskDelay(pdMS_TO_TICKS(35));continue;}
   splash=false;W4BUI::setState(W4BUI::BOOT,W4BUI::READY);
   W4BUI::setForeground(active?W4BUI::VIEW_OTA:W4BUI::VIEW_WORLD);lastActivity=now;full=true;
  }
  static bool otaParked=false,otaBlank=false;
  static uint32_t restoreAttempt=0;
  // Keep LCD safely parked only while flash operation is in progress.
  // Full-image PSRAM staging when available; one quiet interval for flash and validation.
  if(active&&page!=OTA){returnPage=page;erasePassword();go(OTA);full=true;}
  if(active&&!otaParked){serviceGlobe(true);W4BUI::serviceLocalHardware();}
  if(active&&W4BOta::displayMustPark()){
   if(!otaBlank){
    if(dimmed){ledcDetach(BL);dimmed=false;}pinMode(BL,OUTPUT);digitalWrite(BL,BL_OFF);
    io->sendCommand(0x28);otaBlank=true;displayReady=false;
   }
   if(!otaParked&&W4BUI::audioQuiescentForOta()&&panel->suspendForOta()){
    otaParked=true;lcdMeasuredKHz=0;
   }
   if(otaParked)otaQuietAck.store(otaQuietRequest.load());
   vTaskDelay(pdMS_TO_TICKS(25));continue;
  }
  if(otaBlank){
   if(otaParked){
    if(restoreAttempt&&now-restoreAttempt<500){vTaskDelay(pdMS_TO_TICKS(30));continue;}
    restoreAttempt=now;
    if(!panel->resumeAfterOta(lcdMHz.load()*1000000UL)){lcdStatus=4;vTaskDelay(pdMS_TO_TICKS(50));continue;}
    otaParked=false;restoreAttempt=0;lcdBounce=rgb->actualBounce()/WIDTH;
    vsyncObserved=rgb->observeVsync();syncBase=rgb->vsyncCounter;syncAt=millis();
   }
   worldKey[0]=0;full=true;lastActivity=millis();
   // An incoming flash request must receive a fresh ACK before writing.
   if(W4BOta::displayMustPark())continue;
   if(!active){go(TouchAdmin::isPage(returnPage)?ADMIN_HOME:returnPage==PASSWORD?WIFI:(returnPage==MSG_EDIT||returnPage==MSG_BROKER)?MSG_CFG:returnPage);serviceGlobe(false);}
   drawPage();rgb->resync();vTaskDelay(pdMS_TO_TICKS(80));io->sendCommand(0x29);
   if(active){pinMode(BL,OUTPUT);digitalWrite(BL,BL_ON);}else brightness();
   otaBlank=false;displayReady=true;
  }
  if(active){
   static uint32_t otaPaintAt=0;
   auto progress=W4BOta::progress();static uint32_t progressKey=UINT32_MAX;static uint8_t lastOtaPhase=255;uint32_t key=uint32_t(progress.phase)*100000u+(progress.total?uint32_t(uint64_t(progress.received)*100/progress.total)*101u+uint32_t(uint64_t(progress.written)*100/progress.total):0u);
   if(full||(progress.phase!=lastOtaPhase)||(key!=progressKey&&now-otaPaintAt>=500)){lastOtaPhase=progress.phase;progressKey=key;otaPaintAt=now;drawOta();panel->flush();full=false;}
   vTaskDelay(pdMS_TO_TICKS(25));continue;
  }
  if(page==OTA){go(TouchAdmin::isPage(returnPage)?ADMIN_HOME:returnPage==PASSWORD?WIFI:(returnPage==MSG_EDIT||returnPage==MSG_BROKER)?MSG_CFG:returnPage);full=true;}
  auto opt=W4BUI::settings();auto desk=W4BUI::desktop();
  if(vsyncObserved&&now-syncAt>=1300){uint32_t n=rgb->vsyncCounter;uint32_t delta=n-syncBase;lcdMeasuredKHz.store((uint64_t(delta)*548u*518u)/(now-syncAt));syncAt=now;syncBase=n;}
  uint32_t newGeoStamp=0;auto renderGeo=W4BUI::geoOptions();const uint8_t* gp=(const uint8_t*)&renderGeo;for(size_t j=0;j<sizeof(renderGeo);j++)newGeoStamp=newGeoStamp*33u+gp[j];newGeoStamp=newGeoStamp*33u+desk.flags;newGeoStamp=newGeoStamp*33u+desk.clock;newGeoStamp=newGeoStamp*33u+desk.frame;newGeoStamp=newGeoStamp*33u+effectiveStyle();static uint8_t prevMotion=255;if(prevMotion!=renderGeo.motion){prevMotion=renderGeo.motion;manualSpin=manualHome=false;manualPanAt=0;}if(geoStamp!=newGeoStamp){geoStamp=newGeoStamp;worldKey[0]=0;if(page==GEO_CFG||page==APPEAR||page==COUNTRIES||page==WORLD||page==CLOCK_VIEW||page==RADIO)full=true;}
  if(now-nightPoll>=1000){nightPoll=now;auto ms=W4BMsg::summary();if(ms.stamp!=msgStamp){msgStamp=ms.stamp;if(page==MESSAGES)full=true;}if(ms.incoming!=msgIncoming&&!W4BUI::radioBusy()){msgIncoming=ms.incoming;if(W4BMsg::config().alert&&!keyMuted)W4BUI::notify(W4BUI::Cue::MESSAGE);}if(!active)brightness();bool link=linkedNow();static bool lastLink=false;W4BUI::pollSupervisor(WiFi.status()==WL_CONNECTED,link,W4BUI::radioBusy());if(link&&!lastLink&&!keyMuted&&(desk.flags&W4BUI::LINK_TONE))W4BUI::notify(W4BUI::Cue::LINK);lastLink=link;}
  uint8_t palette=W4BUI::nightNow()?2:desk.palette;if(palette!=paletteStamp){paletteStamp=palette;theme(palette);full=true;lastFrame=0;}
  if(opt.rotation!=displayRot){displayRot=opt.rotation;panel->setRotation(displayRot);full=true;}
  if(!active&&softAPActive&&!apShown&&page==WORLD&&!W4BUI::radioBusy()){apShown=true;go(QR_VIEW);}if(!softAPActive){apShown=false;if(page==QR_VIEW)go(WORLD);}
  if(!active&&now-keyPoll>=40){keyPoll=now;bool pressed[]={digitalRead(0)==LOW,opt.key3&&io->digitalRead(4)==LOW};
   auto cfg=W4BUI::desktop();
   for(int k=0;k<2;k++){if(k==1&&!opt.key3){keyPending[k]=0;keyPressed[k]=keyPrev[k]=false;continue;}
    if(pressed[k]!=keyPrev[k]){keyPrev[k]=pressed[k];keyAt[k]=now;}
    else if(now-keyAt[k]>=60&&pressed[k]!=keyPressed[k]){keyPressed[k]=pressed[k];if(pressed[k])keyStart[k]=now;else{uint32_t held=now-keyStart[k];lastActivity=now;
      if(held>=7500&&k==0){keyPending[k]=0;}else if(held>=1000){keyPending[k]=0;executeKey(cfg.keys[k*3+2]);}
      else if(keyPending[k]&&now-keyPending[k]<400){keyPending[k]=0;executeKey(cfg.keys[k*3+1]);}
      else keyPending[k]=now;
    }}
    if(!keyPressed[k]&&keyPending[k]&&now-keyPending[k]>=400){keyPending[k]=0;executeKey(cfg.keys[k*3]);}
   }
  }
  if(opt.idle)W4BUI::setState(W4BUI::CLOCK,page==CLOCK_VIEW&&!W4BUI::runtimePaused(W4BUI::CLOCK)?W4BUI::RUNNING:W4BUI::SUSPENDED);
  if(opt.boot&&W4BUI::state(W4BUI::BOOT)==W4BUI::WAITING)W4BUI::setState(W4BUI::BOOT,W4BUI::READY);
  if(optionsStamp!=W4BUI::settingStamp()){optionsStamp=W4BUI::settingStamp();worldKey[0]=0;if(page==MODULES||page==OPTIONS||page==WORLD||page==CLOCK_VIEW||page==GEO_CFG||page==APPEAR||page==ADVANCED||page==AUDIO_CFG||page==KEYS_CFG||page==CLIMATE_CFG)full=true;}
  if(!active&&now-lastCallPoll>=350){lastCallPoll=now;pollCall(now);}
  if(!active&&(page==WORLD||page==RADIO)&&!W4BUI::runtimePaused(W4BUI::CLOCK)&&W4BUI::idleDue(opt,W4BUI::VIEW_WORLD,W4BUI::radioBusy()||liveCall,now-lastActivity)){autoClock=true;go(CLOCK_VIEW);}
  if(opt.screenOff&&autoClock&&page==CLOCK_VIEW&&!backlightOff&&now-lastActivity>=uint32_t(W4BUI::idleSeconds[opt.delayIndex])*1000u+60000u)setBacklight(true);
  if(autoClock&&page==CLOCK_VIEW&&(!opt.idle||W4BUI::runtimePaused(W4BUI::CLOCK))){autoClock=false;go(WORLD);}
  if(!active){
   uint32_t deadline=lcdDeadline.load();uint8_t req=lcdRequested.exchange(0);
   bool safe=waveshareCanRestart();
   if(deadline&&(int32_t)(now-deadline)>=0){
    lcdConfirm.store(false);if(safe){if(rgb->changePclk(lcdBaseline.load()*1000000UL)){lcdMHz.store(lcdBaseline.load());lcdDeadline.store(0);lcdStatus.store(3);lcdRepair.store(true);}else lcdStatus.store(4);full=true;}
   }else if(lcdConfirm.exchange(false)&&deadline){
    uint32_t khz=lcdMeasuredKHz.load(),wanted=lcdMHz.load()*1000u;
    if(!safe)lcdStatus.store(6);
    else if(!khz||khz+800<wanted||khz>wanted+800)lcdStatus.store(8);
    else if(W4BUI::confirmLcdPreference(lcdMHz.load())){lcdBaseline.store(lcdMHz.load());lcdDeadline.store(0);lcdStatus.store(2);}else lcdStatus.store(9);full=true;
   }
   if(req){if(!safe){lcdRequested.store(req);lcdStatus.store(6);}else if(W4BUI::flag(W4BUI::DEVELOPER)&&rgb->changePclk(req*1000000UL)){lcdMHz.store(req);lcdMeasuredKHz.store(0);syncAt=now;syncBase=rgb->vsyncCounter;lcdDeadline.store(now+30000);lcdStatus.store(1);lcdRepair.store(true);full=true;}else lcdStatus.store(4);}
   if(safe&&lcdRepair.exchange(false)){if(rgb->resync()){lcdRepairs.fetch_add(1);if(!lcdDeadline.load()&&lcdStatus.load()!=3)lcdStatus.store(5);}else lcdStatus.store(4);full=true;}
   }
  if(!active){int x=0,y=0,t=readTouch(x,y);
   if(page==TERMINAL){
    bool inPTT=t==1&&x>=12&&x<468&&y>=340&&y<396&&!backlightOff;
    if(!touchedBefore&&inPTT)terminalTouch=true;
    if(terminalTouch&&inPTT)W4BTerminal::press(true);
    else if(terminalTouch){W4BTerminal::press(false);terminalTouch=false;}
   }
   auto tap=[&](int px,int py){lastActivity=now;Page before=page;if(backlightOff){setBacklight(false);go(WORLD);}else touch(px,py);using Cue=W4BUI::Cue;Cue cue=Cue::CLICK;if(before!=page){switch(page){case RADIO:cue=Cue::RADIO;break;case WORLD:cue=Cue::WORLD;break;case WIFI:cue=Cue::NETWORK;break;case ADMIN_HOME:case SYSTEM:cue=Cue::SYSTEM;break;default:break;}}if(!keyMuted)W4BUI::notify(cue);if(!full&&!(before==WORLD&&page==WORLD&&globe&&(globe->solarMap()?mapTap(px,py):W4BUI::globeTap(px,py))!=W4BUI::TAP_NONE)&&!(before==MSG_EDIT&&page==MSG_EDIT)&&!(before==ADMIN_EDIT&&page==ADMIN_EDIT)&&!(before==ADMIN_QUERY&&page==ADMIN_QUERY)&&!(before==PASSWORD&&page==PASSWORD))panel->flush();};
   if(t==1){
    if(!touchedBefore){touchedBefore=true;lastActivity=now;gesturePage=page;gestureX=x;gestureY=y;gesturePending=W4BUI::flag(W4BUI::GESTURES)&&!backlightOff&&(page==WORLD||page==RADIO||page==WIFI)&&y<430&&!(page==WORLD&&(y<98||(globe&&mapTap(x,y)!=W4BUI::TAP_NONE)));if(page==ABOUT&&y<430&&!backlightOff){aboutDragging=true;aboutTouchY=y;aboutTouchPos=aboutPos;}else if(!gesturePending&&!terminalTouch)tap(x,y);}
    else if(aboutDragging&&page==ABOUT){int pos=std::max(0,std::min(340,aboutTouchPos+aboutTouchY-y));if(abs(pos-aboutPos)>=6&&now-aboutFrameAt>=150){aboutPos=pos;aboutFrameAt=now;drawAbout(false);panel->flushRegion(0,50,480,377);}}
    else if(gesturePending&&gesturePage==page){
     int dx=x-gestureX,dy=y-gestureY;
     if(gestureY<48&&dy>75){gesturePending=false;noticeReturn=page;go(NOTICES);}
     else if(abs(dx)>100&&abs(dx)>abs(dy)*2){gesturePending=false;Page main[]={WORLD,RADIO,WIFI,ADMIN_HOME};int at=0;for(int j=0;j<4;j++)if(main[j]==page)at=j;go(main[(at+(dx<0?1:3))%4]);}
    }touchAt=now;
   }else if(t==0||(t<0&&touchedBefore&&now-touchAt>500)){if(touchedBefore&&gesturePending&&gesturePage==page){gesturePending=false;tap(gestureX,gestureY);}touchedBefore=false;gesturePending=false;aboutDragging=false;}
  }
  // Scope is already updated by go(): globe/IMU stopped before repainting menu/clock.
  serviceGlobe(active);W4BUI::serviceLocalHardware();
  screenRequested=backlightOff||active?0:screenMask(page);
  screenActive=(globe?W4BScreen::ATLAS:0)|(liveAllocated()?W4BScreen::HISTORY:0)|(networks?W4BScreen::SCAN:0)|
   (W4BAdmin::state()!=W4BAdmin::CLOSED?W4BScreen::ADMIN:0)|(W4BTerminal::status().ready?W4BScreen::TERMINAL:0);
  uint32_t gs=W4BUI::state(W4BUI::GLOBE);if((page==WORLD||page==CLOCK_VIEW)&&globeStateStamp!=gs){globeStateStamp=gs;full=true;}
  if(page==SCAN&&wifiLocalScanState()!=lastScan){lastScan=wifiLocalScanState();full=true;}
  if(page==CONNECTING){
   auto s=wifiTryState();
   if(s==WIFI_TRY_OK){wifiTryClear();msg("Red guardada");go(WIFI);}
   else if(s==WIFI_TRY_FAILED){wifiTryClear();msg("No conecto. Revise clave.");go(WIFI);}
  }
  TouchAdmin::poll();
  if(page==TERMINAL){auto st=W4BTerminal::status();static uint32_t old=0;uint32_t sig=uint32_t(st.enabled)|(uint32_t(st.monitor)<<1)|(uint32_t(st.txAllowed)<<2)|(uint32_t(st.ready)<<3)|(uint32_t(st.held)<<4)|(uint32_t(st.micOK)<<5)|(uint32_t(st.onAir)<<6)|(uint32_t(st.txCaps)<<8)|(uint32_t(st.codec)<<16)|(uint32_t(W4BUI::settings().volume)<<24);sig^=(uint32_t(st.agc)<<7)|(uint32_t(st.error)<<12)|(uint32_t(st.wide)<<15);sig^=uint32_t(W4BUI::micTestState())*0x12345u;sig^=uint32_t(W4BUI::micTestKind())*0x6234u;sig^=W4BTerminal::localTest()?0x01000000u:0;sig^=W4BTerminal::draining()?0x02000000u:0;if(sig!=old){old=sig;full=true;}}

  if(page==ACTIVITY&&now-tick>=3000)full=true;
  if(page==POWER_CFG&&!backlightOff){static uint32_t powerPageAt=0;if(now-powerPageAt>=10000){powerPageAt=now;full=true;}}
  if((page==AUDIO_CFG||page==CLIMATE_CFG||page==DBG_MODULES||page==HW_TEST&&!pattern||page==NOTICES||page==DEV_MENU||page==LCD_LAB||page==MODE_SELECT)&&now-tick>=1000)full=true;
  if(page==MODULES&&serviceStamp!=moduleSignature()&&now-tick>=500)full=true;
  if(full){drawPage();tick=now;if(page==WORLD||orbitalClock())lastFrame=0;}
  else if(now-tick>=1500){
   tick=now;dirty=false;if(page==RADIO)radioStatus();else if(page==WIFI)wifiStatus();else if(page==DIAG)drawMetrics();else if(page==CLOCK_VIEW&&clockStamp!=clockSignature()){drawClock();dirty=true;}
   if(dirty)panel->flush();
  }
  if(!backlightOff&&page==TERMINAL_CFG){static uint32_t txDiagAt=0;if(now-txDiagAt>=1000){txDiagAt=now;terminalInteropStats();panel->flushRegion(12,286,456,140);}}
  if(!backlightOff&&livePage(page)&&now-liveAt>=1000){liveSample(now);liveBody();liveAt=now;panel->flushRegion(0,86,480,342);}
  if(!backlightOff&&(page==WORLD||page==TERMINAL)&&now-vuAt>=250){
   vuAt=now;auto st=W4BTerminal::status();auto meter=W4BTerminal::meter();
   static uint32_t oldVu=UINT32_MAX;static Page oldPage=MAP_TEST;
   uint32_t sig=(uint32_t(st.enabled)<<31)|(uint32_t(st.monitor)<<30)|(uint32_t(meter.tx)<<29)|(uint32_t(meter.active)<<28)|(uint32_t(meter.limited)<<27)|(uint32_t(meter.inputRms/256)<<19)|(uint32_t(meter.outputRms/256)<<11)|(uint32_t(meter.inputPeak/1024)<<5)|uint32_t(meter.outputPeak/2048);
   if(oldPage!=page||sig!=oldVu){oldPage=page;oldVu=sig;if(page==WORLD){worldMeter();panel->flushRegion(200,5,128,38);}else{terminalMeter();panel->flushRegion(12,77,456,57);}}
   static uint32_t terminalAt=0;if(page==TERMINAL&&now-terminalAt>=1000){terminalAt=now;terminalHeaderLine();terminalDiag();panel->flushRegion(14,48,452,27);panel->flushRegion(12,398,456,28);}
  }
  if(!backlightOff){static uint32_t powerAt=0;if(now-powerAt>=1000){powerAt=now;worldPower();}}
  if(!backlightOff&&page==WORLD){static uint32_t linkAt=0;if(now-linkAt>=1000){linkAt=now;worldLinkInfo();}}
  if(page==WORLD&&worldInfoDirty){drawWorldInfo();panel->flushRegion(12,371,456,52);}
  if(!backlightOff&&(page==WORLD||orbitalClock())&&globe&&(!lastFrame||now-lastFrame>= (globe->solarMap()?std::max<uint32_t>(300u,uint32_t(W4BUI::frameInterval(liveCall))):uint32_t(W4BUI::frameInterval(liveCall))))){
   if(globe->update(now)||!lastFrame){auto pixels=globe->draw(BG);if(pixels){if(globe->solarMap()){time_t utc=time(nullptr);if(utc<1700000000)utc=W4BUI::localRtcTime();tm t{};char timeLabel[40]="UTC pendiente";if(utc>=1700000000&&gmtime_r(&utc,&t))strftime(timeLabel,sizeof(timeLabel),"%d/%m/%Y  %H:%M UTC",&t);panel->draw16bitRGBBitmap(16,98,pixels,W4BGlobe::SOLAR_W,W4BGlobe::SOLAR_H);panel->fillRect(12,332,456,31,BG);text(18,333,timeLabel,CYAN,1,440);text(18,350,globe->solarValid()?"DIA / NOCHE  -  GREYLINE":"Hora solar no disponible",MUTED,1,440);panel->flushRegion(12,98,456,265);}else{panel->draw16bitRGBBitmap(80,49,pixels,W4BGlobe::DIAMETER,W4BGlobe::DIAMETER);panel->flushRegion(80,49,W4BGlobe::DIAMETER,W4BGlobe::DIAMETER);}globePaintAt=millis();}}lastFrame=millis();
   if(!globe->spinning()&&!globe->transitioning()&&now-globePaintAt>10000&&globe->scratchReady())globe->releaseScratch();
  }
  if(now-lastMetrics>=30000){W4BHealth::stackSample(W4BHealth::LCD);lastMetrics=now;addLogMessage("[W4B Desktop] RAM interna="+String(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))+" min="+String(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))+" bloque="+String(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))+" PSRAM="+String(ESP.getFreePsram())+" LCD stack libre="+String(uxTaskGetStackHighWaterMark(nullptr)));}
  vTaskDelay(pdMS_TO_TICKS(35));
 }
}
}
void initWaveshareDisplay(){
 digitalWrite(W4B::BL,W4B::BL_OFF);pinMode(W4B::BL,OUTPUT);digitalWrite(W4B::BL,W4B::BL_OFF);
 lcdWorker=true;
 if(xTaskCreatePinnedToCore(displayTask,"W4B Desktop LCD",7168,nullptr,1,nullptr,1)!=pdPASS){lcdWorker=false;addLogMessage("[W4B Desktop] Tarea LCD no iniciada");}
}
