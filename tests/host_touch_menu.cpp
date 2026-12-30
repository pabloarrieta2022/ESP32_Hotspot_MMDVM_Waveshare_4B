#include "src/display/w4b_touch_directory.h"
// Compile the real LCD menu against small display/Arduino shims; no simulated hardware claim.
#include "src/display/w4b_touch_admin.h"
#include "src/display/w4b_rf_entry.h"
#include "src/display/w4b_keyboard.h"
#include <algorithm>
#include <cstring>
#include <cstdio>
enum Page:uint8_t{RADIO,SYSTEM,WIFI,SCAN,PASSWORD,CONNECTING,RESET_CONFIRM,OTA,MODULES,OPTIONS,CITIES,DIAG,WORLD,CLOCK_VIEW,ABOUT,ACTIVITY,ADVANCED,QR_VIEW,PROFILES,DESKTOP_MENU,AUDIO_CFG,KEYS_CFG,APPEAR,CLIMATE_CFG,DEV_MENU,DBG_MODULES,DBG_TRACE,HW_TEST,NOTICES,UTILS,NIGHT_CFG,LCD_LAB,MODE_SELECT,GEO_CFG,COUNTRIES,MESSAGES,MSG_CFG,MSG_COMPOSE,MSG_EDIT,MSG_DETAIL,MSG_BROKER,MSG_CLEAR,ADMIN_HOME,ADMIN_LANG,ADMIN_GROUP,ADMIN_SECTION,ADMIN_FORM,ADMIN_EDIT,ADMIN_CONFIRM,ADMIN_WEB,ADMIN_DIR,ADMIN_QUERY,TERMINAL,LIVE_STATUS,LIVE_NETWORK,LIVE_RADIO,LIVE_MODEM,STYLE_PICK,MAP_TEST,POWER_CFG};
Page page=WORLD;bool full=false,softAPActive=false;uint16_t webServerPort=80;
uint16_t BG=0,CARD=1,CARD2=8,INK=2,MUTED=3,AMBER=4,GREEN=5,LINE=6,CYAN=7;
uint8_t keyMode=0;
struct Panel {void fillScreen(int){}void drawFastHLine(int,int,int,int){}void fillRoundRect(int,int,int,int,int,int){}void flushRegion(int,int,int,int){}};
Panel p;Panel*panel=&p;
struct IP{String toString(){return "192.168.4.1";}};struct WIFI{IP localIP(){return {};}IP softAPIP(){return {};}} WiFi;
void label(int,int,int,const char*,int,int,bool=false,bool=false){}
void text(int,int,const char*,int=0,int=2,int=450){}
void centered(int,const char*,int=0,int=2){}
void button(int,int,int,int,const char*,bool=false,int=1,int=2){}
void menuCard(int,int,int,int,int=0,int=0){}
void header(const char*){}
namespace TouchAdmin {void transition(Page,Page);}
void go(Page p){if(page!=p)TouchAdmin::transition(page,p);page=p;}
void msg(const char*){}
void openPower(Page){go(POWER_CFG);}
void drawKeyboard(W4BKeyboard::Layout){}
void drawKeyboardControls(const char*,const char* ="OK"){}
void drawNumericControls(){}
bool hostYsfMode=true,hostYsfSwitch=false,hostYsfManual=false;int hostYsfLink=-1;unsigned hostYsfActivations=0;
bool touchYsfModeActive(){return hostYsfMode&&!hostYsfSwitch;}
bool touchYsfModeSwitching(){return hostYsfSwitch;}
bool touchYsfSavedManual(){return hostYsfManual;}
bool touchYsfActivate(){++hostYsfActivations;hostYsfSwitch=true;return true;}
int touchYsfTargetState(uint32_t,const char*,uint16_t){return hostYsfLink;}

bool hostIdle=true;unsigned hostReboots=0;unsigned long hostTick=100;
bool waveshareCanRestart(){return hostIdle;}
bool restartRfNow(){if(!hostIdle)return false;++hostReboots;return true;}
unsigned long millis(){return hostTick;}
// The ESP32-S3 ROM ets_sys.h declares global STATUS::BUSY. Reproduce the name collision.
enum STATUS { OK, FAIL, BUSY };
#include "src/display/w4b_touch_menu.inc"
