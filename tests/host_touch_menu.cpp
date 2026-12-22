#include "src/display/w4b_touch_directory.h"
// Compile the real LCD menu against small display/Arduino shims; no simulated hardware claim.
#include "src/display/w4b_touch_admin.h"
#include <algorithm>
#include <cstring>
#include <cstdio>
enum Page:uint8_t{RADIO,SYSTEM,WIFI,SCAN,PASSWORD,CONNECTING,RESET_CONFIRM,OTA,MODULES,OPTIONS,CITIES,DIAG,WORLD,CLOCK_VIEW,ABOUT,ACTIVITY,ADVANCED,QR_VIEW,PROFILES,DESKTOP_MENU,AUDIO_CFG,KEYS_CFG,APPEAR,CLIMATE_CFG,DEV_MENU,DBG_MODULES,DBG_TRACE,HW_TEST,NOTICES,UTILS,NIGHT_CFG,LCD_LAB,MODE_SELECT,GEO_CFG,COUNTRIES,MESSAGES,MSG_CFG,MSG_COMPOSE,MSG_EDIT,MSG_DETAIL,MSG_BROKER,MSG_CLEAR,ADMIN_HOME,ADMIN_LANG,ADMIN_GROUP,ADMIN_SECTION,ADMIN_FORM,ADMIN_EDIT,ADMIN_CONFIRM,ADMIN_WEB,ADMIN_DIR,ADMIN_QUERY};
Page page=WORLD;bool full=false,softAPActive=false;uint16_t webServerPort=80;
uint16_t BG=0,CARD=1,INK=2,MUTED=3,AMBER=4,GREEN=5,LINE=6,CYAN=7;
uint8_t keyMode=0;
struct Panel {void fillScreen(int){}void drawFastHLine(int,int,int,int){}void fillRoundRect(int,int,int,int,int,int){}void flushRegion(int,int,int,int){}};
Panel p;Panel*panel=&p;
struct IP{String toString(){return "192.168.4.1";}};struct WIFI{IP localIP(){return {};}IP softAPIP(){return {};}} WiFi;
void label(int,int,int,const char*,int,int,bool=false,bool=false){}
void text(int,int,const char*,int=0,int=2,int=450){}
void centered(int,const char*,int=0,int=2){}
void button(int,int,int,int,const char*,bool=false,int=1,int=2){}
void go(Page p){page=p;}
void msg(const char*){}
const char* keys(){return "abcdefghijklmnopqrstuvwxyz0123456789.";}
bool waveshareCanRestart(){return true;}
unsigned long millis();
// The ESP32-S3 ROM ets_sys.h declares global STATUS::BUSY. Reproduce the name collision.
enum STATUS { OK, FAIL, BUSY };
#include "src/display/w4b_touch_menu.inc"
