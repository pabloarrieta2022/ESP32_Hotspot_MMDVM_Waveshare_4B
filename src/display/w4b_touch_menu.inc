// Included inside waveshare_display.cpp's private namespace, after existing widgets.
// The LCD catalog uses existing native pages plus the shared web form adapter.
namespace TouchAdmin {
using W4BAdmin::L;
using namespace W4BAdmin;
struct Section {uint8_t group;L name;const char* url;int16_t entries[13];};
constexpr int16_t P(Page page){return 100+page;}
constexpr int16_t END=-1;
const L groups[]={
 {"Estado y actividad","Status & activity","Status & Aktivitaet"},
 {"Identidad y radio","Station & radio","Station & Funk"},
 {"Modos digitales","Digital modes","Digitalmodi"},
 {"Cross Modes","Cross Modes","Cross Modes"},
 {"Red y Wi-Fi","Network & Wi-Fi","Netz & WLAN"},
 {"Servicios y mensajes","Services & messages","Dienste & Nachrichten"},
 {"Pantalla y audio","Display & audio","Anzeige & Ton"},
 {"Sistema y seguridad","System & security","System & Sicherheit"}};
const Section sections[]={
 {0,{"Estado en vivo","Live status","Live-Status"},"/w4b-live",{P(LIVE_STATUS),P(LIVE_NETWORK),P(LIVE_RADIO),P(LIVE_MODEM),END}},
 {0,{"Actividad","Live activity","Aktivitaet"},"/live",{P(ACTIVITY),END}},
 {0,{"Diagnostico y avisos","Diagnostics & notices","Diagnose & Meldungen"},"/system-status",{P(DIAG),P(NOTICES),END}},
 {0,{"Acerca del equipo","System info","Systeminfo"},"/system-info",{P(ABOUT),END}},
 {1,{"Identidad / estacion","Station identity","Stationsdaten"},"/system-hotspot",{F_station,F_hotspot,END}},
 {1,{"Modem y frecuencia","Modem and frequency","Modem und Frequenz"},"/system-modem",{F_rf,F_cwid,F_modemdebug,END}},
 {1,{"Modo de operacion","Operating mode","Betriebsart"},"/mode-select",{P(MODE_SELECT),END}},
 {2,{"YSF / C4FM","YSF / C4FM","YSF / C4FM"},"/mode-ysf",{F_ysflink,F_fcslink,F_ysfunlink,F_ysf,END}},
 {2,{"DMR","DMR","DMR"},"/mode-dmr",{F_dmrtg,F_dmr,F_dmrunlink,F_single,F_ta,F_self,F_xlxlink,F_xlxoff,END}},
 {2,{"D-STAR","D-STAR","D-STAR"},"/mode-dstar",{F_dstarlink,F_dstarunlink,F_dstar,END}},
 {2,{"M17","M17","M17"},"/mode-m17",{F_m17link,F_m17unlink,F_m17,END}},
 {2,{"NXDN","NXDN","NXDN"},"/mode-nxdn",{F_nxdnlink,F_nxdnunlink,F_nxdnid,F_nxdn,END}},
 {2,{"P25","P25","P25"},"/mode-p25",{F_p25link,F_p25unlink,F_p25,END}},
 {2,{"POCSAG","POCSAG","POCSAG"},"/mode-pocsag",{F_pager,F_pocsag,END}},
 {3,{"C4FM > DMR","C4FM > DMR","C4FM > DMR"},"/mode-ysf2dmr",{F_ysf2dmr,F_dmr,F_ysf,END}},
 {3,{"C4FM > NXDN","C4FM > NXDN","C4FM > NXDN"},"/mode-ysf2nxdn",{F_nxdnlink,F_nxdn,F_nxdnid,F_ysf,END}},
 {3,{"C4FM > P25","C4FM > P25","C4FM > P25"},"/mode-ysf2p25",{F_p25link,F_p25,F_ysf,END}},
 {3,{"NXDN > DMR","NXDN > DMR","NXDN > DMR"},"/mode-nxdn2dmr",{F_nxdn2dmr,F_dmr,F_nxdn,F_nxdnid,END}},
 {3,{"NXDN > YSF","NXDN > YSF","NXDN > YSF"},"/mode-nxdn2ysf",{F_ysflink,F_ysf,F_nxdn,F_nxdnid,END}},
 {3,{"P25 > YSF","P25 > YSF","P25 > YSF"},"/mode-p252ysf",{F_ysflink,F_ysf,F_p25,END}},
 {3,{"DMR > YSF","DMR > YSF","DMR > YSF"},"/mode-dmr2ysf",{F_dmr2ysf,F_ysflink,F_ysf,END}},
 {3,{"DMR > NXDN","DMR > NXDN","DMR > NXDN"},"/mode-dmr2nxdn",{F_dmr2nxdn,F_nxdnlink,F_nxdn,F_nxdnid,END}},
 {4,{"Conectar Wi-Fi","Connect Wi-Fi","WLAN verbinden"},"/system-wifi",{P(WIFI),F_ap,END}},
 {4,{"Red, DNS y NTP","Network, DNS, NTP","Netz, DNS, NTP"},"/system-network",{F_network,F_time,END}},
 {4,{"WireGuard VPN","WireGuard VPN","WireGuard VPN"},"/service-wireguard",{F_wg,F_wgconfig,END}},
 {4,{"UniversalMesh","UniversalMesh","UniversalMesh"},"/service-espnow",{F_mesh,F_meshmodes,END}},
 {5,{"Consola de mensajes","Message console","Nachrichtenkonsole"},"/w4b-messages",{P(MESSAGES),P(MSG_CFG),END}},
 {5,{"Servicios locales","Local services","Lokale Dienste"},"/system-hardware",{P(MODULES),END}},
 {5,{"MQTT","MQTT","MQTT"},"/service-mqtt",{F_mqtt,F_mqttbroker,F_mqttauth,F_mqtttopics,F_mqttadvanced,F_mqtttoken,END}},
 {5,{"Telegram","Telegram","Telegram"},"/service-telegram",{F_telegram,F_telegrambot,F_telegramric,END}},
 {5,{"DAPNET","DAPNET","DAPNET"},"/service-dapnet",{F_dapnet,F_pocsag,END}},
 {5,{"HamPager","HamPager","HamPager"},"/service-hampager",{F_hampager,END}},
 {6,{"Audio y microfono","Audio & microphone","Ton & Mikrofon"},"/system-hardware",{P(TERMINAL),P(AUDIO_CFG),END}},
 {6,{"Atlas Solar","Solar Atlas","Solaratlas"},"/w4b-desktop#mundo",{P(GEO_CFG),END}},
 {6,{"Pantalla y pulsadores","Display & buttons","Anzeige & Tasten"},"/w4b-desktop",{P(APPEAR),P(KEYS_CFG),P(LCD_LAB),P(ADVANCED),END}},
 {6,{"Reposo, reloj y clima","Idle, clock & weather","Ruhe, Uhr & Wetter"},"/w4b-desktop",{P(CLOCK_VIEW),P(CLIMATE_CFG),P(NIGHT_CFG),END}},
 {7,{"Bateria y energia","Battery & power","Akku & Energie"},"/w4b-power",{P(POWER_CFG),END}},
 {7,{"Seguridad y reinicio","Security & reboot","Sicherheit & Neustart"},"/system-admin",{F_security,F_reboot,F_restartservices,P(RESET_CONFIRM),END}},
 {7,{"Firmware y OTA","Firmware & OTA","Firmware & OTA"},"/system-firmware",{F_fwcheck,F_fwbanner,END}},
 {7,{"Archivos y base DMR","Files & DMR database","Dateien & DMR-Datenbank"},"/system-database",{F_lfsdelete,F_refresh,F_lfsmkdir,F_lfsowner,END}},
 {7,{"Actualizar listas","Server lists","Serverlisten"},"/system-lists",{F_refresh,F_pause,END}},
 {7,{"Copia y restauracion","Backup & restore","Sicherung & Restore"},"/system-backup",{P(PROFILES),F_backupsave,F_backupload,F_backupdelete,END}},
 {7,{"Desarrollo y autodiagnostico","Developer & self test","Entwicklung & Selbsttest"},"/system-serialmonitor",{P(DEV_MENU),P(DBG_TRACE),P(HW_TEST),P(UTILS),END}},
};
// Browser-only player/upload/large file operations remain available in web,
// but absent/unavailable hardware (SD, legacy OLED, wired Ethernet) is not a tile.
Page nativeEntry=WORLD,nativeParent=ADMIN_SECTION,formParent=ADMIN_SECTION;bool nativeReturn=false;
Page nativeTrail[8]{};uint8_t nativeDepth=0;
uint8_t rfStep=3;uint32_t rfRestartUntil=0;bool failedOpen=false;
uint8_t group=0,section=0,listPage=0,itemPage=0,formId=0,field=0,formPage=0;
W4BAdmin::State seen=W4BAdmin::CLOSED;uint8_t oldLang=255;
char edit[MAX_VALUE+1]{};
char query[65]{};
W4BDirectory::Results directory{};
bool manualYsf=false,dirFromForm=false;
unsigned dirPage=0;uint32_t dirTick=0;bool dirWaiting=false,dirRetry=false,launchDirectory=false;
int directoryKind(){
 switch(formId){case F_ysflink:return W4BDirectory::YSF;case F_fcslink:return W4BDirectory::FCS;case F_dstarlink:return W4BDirectory::DSTAR;case F_m17link:return W4BDirectory::M17;case F_p25link:return W4BDirectory::P25;case F_nxdnlink:return W4BDirectory::NXDN;case F_dmr:return W4BDirectory::DMR;case F_xlxlink:return W4BDirectory::XLX;case F_dmrtg:case F_ysf2dmr:case F_nxdn2dmr:return W4BDirectory::TG;case F_backupload:case F_backupdelete:return W4BDirectory::BACKUP;case F_lfsdelete:return W4BDirectory::FILES;default:return -1;}
}
void requestDir(W4BDirectory::Command action=W4BDirectory::Browse,uint32_t fav=0){
 int k=directoryKind();if(k>=0){if(W4BDirectory::pending()){dirWaiting=true;dirRetry=true;directory={};return;}dirRetry=false;dirWaiting=W4BDirectory::request(W4BDirectory::Kind(k),query,dirPage,action,fav);if(dirWaiting)directory={};}
}
bool submitForm();
void selectDir(unsigned i){
 auto*d=editable();if(!d||i>=directory.count)return;auto&r=directory.rows[i];
 auto put=[&](unsigned n,const char*v){strlcpy(d->value[n],v,sizeof d->value[n]);};
 auto port=[&](unsigned n){char b[8];snprintf(b,sizeof b,"%u",r.port);put(n,b);};
 switch(formId){
 case F_ysflink:{manualYsf=false;put(0,r.id);char host[48],name[17];strlcpy(host,r.host,sizeof host);strlcpy(name,r.name,sizeof name);put(1,host);port(2);put(3,name);break;}
 case F_fcslink:put(0,r.id);break;
 case F_dstarlink:put(0,r.id);if(!d->value[1][0])put(1,"A");put(2,r.host);break;
 case F_m17link:put(0,r.id);if(!d->value[1][0])put(1,"A");put(2,r.host);if(r.port)port(3);break;
 case F_p25link:case F_nxdnlink:put(0,r.id);put(1,r.host);port(2);break;
 case F_dmr:put(0,"dmr");put(1,r.host);port(3);break;
 case F_backupload:case F_backupdelete:put(1,r.id);break;
 case F_xlxlink:{put(0,r.id);char m[2]={char(r.port),0};if(r.port>='A'&&r.port<='Z')put(1,m);break;}
 case F_dmrtg:case F_ysf2dmr:case F_nxdn2dmr:put(0,r.id);break;
 case F_lfsdelete:put(0,r.host);break;
 default:return;
 }
 formPage=0;go(ADMIN_FORM);if(formId==F_ysflink||formId==F_fcslink)submitForm();
}

bool invalid=false,ysfModeError=false;
uint32_t ysfTargetId=0;uint16_t ysfTargetPort=0;char ysfTargetHost[48]{},ysfTargetName[17]{};
int ysfStatusSeen=-99;uint8_t ysfModeSeen=255;uint32_t ysfStatusAt=0;
bool isLinkForm(){return formId==F_ysflink||formId==F_fcslink||formId==F_dstarlink||formId==F_m17link||formId==F_p25link||formId==F_nxdnlink||formId==F_xlxlink;}
void clearYsfTarget(){ysfTargetId=0;ysfTargetPort=0;ysfTargetHost[0]=ysfTargetName[0]=0;ysfStatusSeen=-99;ysfModeSeen=255;ysfModeError=false;}

bool isPage(Page p){return p>=ADMIN_HOME&&p<=ADMIN_QUERY;}
bool usesDraft(Page p){return p==ADMIN_FORM||p==ADMIN_EDIT||p==ADMIN_CONFIRM||p==ADMIN_DIR||p==ADMIN_QUERY;}
const char* l(const char*es,const char*en,const char*de){return tr({es,en,de});}
const char* pageName(Page p){
 switch(p){
 case TERMINAL:return "Radio Terminal";case WORLD:return l("Mundo","World","Welt");case RADIO:return l("Radio","Radio","Funk");
 case CLOCK_VIEW:return l("Reloj y clima","Clock & weather","Uhr und Wetter");
 case ACTIVITY:return l("Actividad","Activity","Aktivitaet");case DBG_TRACE:return l("Trazas","Trace","Tracing");
 case LIVE_STATUS:return l("Estado en vivo","Live status","Live-Status");case LIVE_NETWORK:return l("Trafico de red","Network traffic","Netzverkehr");case LIVE_RADIO:return l("Datos de radio","Radio details","Funkdaten");case LIVE_MODEM:return l("Modem MMDVM","MMDVM modem","MMDVM-Modem");case DIAG:return l("Diagnostico","Diagnostics","Diagnose");case ABOUT:return l("Acerca de","About","Ueber");
 case NOTICES:return l("Avisos","Notices","Meldungen");case MODE_SELECT:return l("Seleccionar modo","Select mode","Modus waehlen");
 case WIFI:return l("Escanear / conectar Wi-Fi","Scan / connect Wi-Fi","WLAN suchen / verbinden");
 case MESSAGES:return l("Mensajes","Messages","Nachrichten");case MSG_CFG:return l("Ajustes de mensajes","Message settings","Nachrichten-Einstellungen");
 case HW_TEST:return l("Prueba hardware","Hardware test","Hardware-Test");case MODULES:return l("Servicios","Services","Dienste");
 case ADVANCED:return l("Ajustes avanzados","Advanced settings","Erweiterte Einstellungen");case OPTIONS:return l("Opciones LCD","LCD options","LCD-Optionen");case LCD_LAB:return l("Laboratorio LCD","LCD lab","LCD-Labor");
 case DESKTOP_MENU:return l("Escritorio","Desktop","Desktop");case AUDIO_CFG:return l("Audio","Audio","Audio");
 case KEYS_CFG:return l("Pulsadores","Buttons","Tasten");case APPEAR:return l("Apariencia","Appearance","Darstellung");
 case CLIMATE_CFG:return l("Clima","Weather","Wetter");case NIGHT_CFG:return l("Modo nocturno","Night mode","Nachtmodus");
 case DEV_MENU:return l("Desarrollo","Developer","Entwickler");case GEO_CFG:return l("Mapa Atlas Solar","Solar Atlas map","Solaratlas-Karte");
 case PROFILES:return l("Perfiles locales","Local profiles","Lokale Profile");case UTILS:return l("Utilidades","Utilities","Werkzeuge");
 case POWER_CFG:return l("Calibracion y estado","Calibration & status","Kalibrierung & Status");
 case RESET_CONFIRM:return l("Reset de fabrica","Factory reset","Werksreset");default:return l("Abrir","Open","Oeffnen");}
}
void titleBar(const char*title,const char*sub){
 header(title);text(18,49,sub,MUTED,1,444);panel->drawFastHLine(12,65,456,LINE);
}
void foot(const char*right=nullptr){
 button(12,430,right?224:456,42,l("VOLVER","BACK","ZURUECK"));
 if(right)button(244,430,224,42,right,true);
}
void row(int i,const char*name,const char*sub,const char*right=nullptr){
 int y=72+i*56;menuCard(12,y,456,51);
 label(30,y+7,391,name,INK,1,false,true);
 if(sub)text(30,y+28,sub,MUTED,1,378);
 text(423,y+17,right?right:">",CYAN,1,41);
}
unsigned sectionCount(){unsigned n=0;for(auto&s:sections)if(s.group==group)n++;return n;}
int sectionAt(unsigned index){for(unsigned i=0;i<sizeof(sections)/sizeof(sections[0]);i++)if(sections[i].group==group){if(!index)return i;index--;}return -1;}
unsigned entryCount(){unsigned n=0;for(int e:sections[section].entries){if(e<0)break;n++;}return n;}
void pager(unsigned p,unsigned total){
 button(12,357,110,35,"<",p>0);button(358,357,110,35,">",(p+1)*5<total);
 char t[26];snprintf(t,sizeof(t),"%u / %u",p+1,std::max(1u,(total+4)/5));centered(368,t,MUTED,1);
}
const char* stateText(W4BAdmin::State s){
 switch(s){
 case W4BAdmin::LOADING:return l("Leyendo configuracion...","Reading settings...","Lese Einstellungen...");
 case W4BAdmin::SAVING:return l("Guardando...","Saving...","Speichere...");
 case W4BAdmin::SAVED:return l("Guardado. Algunos ajustes requieren reinicio.","Saved. Some settings require restart.","Gespeichert. Teils Neustart erforderlich.");
 case W4BAdmin::BUSY:return l("Radio u OTA activa. Reintente.","Radio or OTA busy. Retry.","Funk oder OTA aktiv. Erneut versuchen.");
 case W4BAdmin::FAILED:return l("No guardado. Revise datos o NVS.","Not saved. Check values or NVS.","Nicht gespeichert. Daten / NVS pruefen.");
 case W4BAdmin::CONFLICT:return l("Cambio externo. Vuelva a abrir.","Changed elsewhere. Reopen.","Extern geaendert. Neu oeffnen.");
 case W4BAdmin::TOO_LONG:return l("Valor largo: editar en web.","Value too long: edit in web.","Wert zu lang: im Web bearbeiten.");
 case W4BAdmin::UNAVAILABLE:return l("No disponible. Espere reposo / use web.","Unavailable. Wait for idle / use web.","Nicht verfuegbar. Warten / Web nutzen.");
 default:return l("Editar campos y guardar al finalizar.","Edit fields, then save.","Felder bearbeiten, dann speichern.");}
}
// One entry point for local pages and shared forms. Direct shortcuts retain their origin.
void openNative(Page target,Page parent=ADMIN_SECTION){
 if(target==POWER_CFG){openPower(parent);return;}
 nativeEntry=target;nativeParent=parent;
 nativeReturn=target!=WORLD&&target!=RADIO&&target!=WIFI&&target!=CLOCK_VIEW;
 nativeDepth=nativeReturn?1:0;if(nativeDepth)nativeTrail[0]=target;
 go(target);
}
void openForm(unsigned id,Page parent=ADMIN_SECTION){
 formId=id;formParent=parent;formPage=0;invalid=false;seen=W4BAdmin::CLOSED;launchDirectory=false;dirWaiting=false;dirRetry=false;directory={};query[0]=0;dirPage=0;
 manualYsf=false;dirFromForm=false;clearYsfTarget();rfRestartUntil=0;rfStep=3;failedOpen=!W4BAdmin::open(id);go(ADMIN_FORM);
}
void quickFrequency(Page parent){openForm(F_rf,parent);}
void quickReflector(Page parent){openForm(F_ysflink,parent);launchDirectory=!failedOpen;}
void openDirectoryForm(unsigned id,Page parent=ADMIN_SECTION){openForm(id,parent);launchDirectory=!failedOpen;}

void frequencyText(const Draft&d,unsigned i,char*b,size_t n){
 W4BRfEntry::formatMHz(uint32_t(strtoul(d.value[i],nullptr,10)),b,n);
}
void setHz(Draft&d,unsigned i,uint32_t hz){snprintf(d.value[i],sizeof d.value[i],"%lu",(unsigned long)hz);}
bool frequencyEdit(){return formId==F_rf&&field<2;}
bool submitForm(){
 invalid=false;auto*d=editable();if(!d)return false;
 const Form&f=forms[formId];
 if(formId==F_ysflink&&manualYsf){
  // A directory ID always wins in the shared web handler; manual must be ID 0.
  strcpy(d->value[0],"0");
  char* host=d->value[1];size_t start=0,n=strlen(host);while(start<n&&host[start]==' ')++start;while(n>start&&host[n-1]==' ')--n;
  memmove(host,host+start,n-start);host[n-start]=0;
  if(strlen(host)<3||strpbrk(host," \t/")){invalid=true;full=true;return false;}
 }
 for(unsigned i=0;i<f.count;i++)if(!validate(f.fields[i],d->value[i])){
  invalid=true;formPage=formId==F_rf?(i<2?0:1):i/5;full=true;return false;
 }
 ysfModeError=false;go(ADMIN_CONFIRM);return true;
}
void drawRfQuick(){
 auto st=state();auto*d=editable();if(failedOpen|| (d&&d->form!=formId))d=nullptr;
 titleBar(l("Frecuencia del modem","Modem frequency","Modem-Frequenz"),l("MHz  |  RX / TX del hotspot","MHz  |  Hotspot RX / TX","MHz  |  Hotspot RX / TX"));
 if(!d){
  if(!failedOpen&&st==W4BAdmin::SAVED){
   centered(112,l("Frecuencia guardada","Frequency saved","Frequenz gespeichert"),GREEN,2);
   text(18,165,l("Reinicie para aplicar al modem.","Reboot to apply to the modem.","Neustart zum Anwenden."),INK,2,444);
   text(18,217,l("Solo con radio y OTA en reposo.","Only when radio and OTA are idle.","Nur bei Funk / OTA im Leerlauf."),MUTED,1,444);
   button(12,313,456,65,rfRestartUntil?l("CONFIRMAR REINICIO","CONFIRM REBOOT","NEUSTART BESTAETIGEN"):l("REINICIAR AHORA","REBOOT NOW","JETZT NEUSTARTEN"),true);
   text(18,395,invalid?l("Radio u OTA activas. Reintente.","Radio or OTA active. Retry.","Funk oder OTA aktiv. Erneut versuchen."):l("O vuelva y reinicie luego.","Or go back and reboot later.","Oder spaeter neu starten."),invalid?AMBER:MUTED,1,444);
  }else text(16,102,failedOpen?l("Editor ocupado / PSRAM insuficiente.","Editor busy / low PSRAM.","Editor belegt / PSRAM knapp."):stateText(st),AMBER,2,448);
  foot();return;
 }
 for(unsigned i=0;i<2;i++){
  int y=72+i*85;char b[20];frequencyText(*d,i,b,sizeof b);
  menuCard(12,y,456,78);
  text(24,y+7,i?"TX (MHz)":"RX (MHz)",MUTED,1,430);
  button(20,y+28,65,43,"-");button(94,y+28,292,43,b,true,CARD2,2);button(395,y+28,65,43,"+");
 }
 const char*steps[]={"1 kHz","5 kHz","6.25 kHz","12.5 kHz","25 kHz","100 kHz","1 MHz"};
 char step[44];snprintf(step,sizeof step,"%s: %s",l("PASO","STEP","SCHRITT"),steps[rfStep]);
 button(12,245,456,42,step,true,CARD2,1);
 button(12,293,224,42,l("RX = TX (copiar TX)","RX = TX (copy TX)","RX = TX (TX kopieren)"),false,CARD,1);
 button(244,293,224,42,l("TX = RX (simplex)","TX = RX (simplex)","TX = RX (Simplex)"),false,CARD,1);
 button(12,342,456,45,l("OTROS AJUSTES RF","OTHER RF SETTINGS","WEITERE HF-EINSTELLUNGEN"),false,CARD,1);
 text(16,400,invalid?l("Revise el rango / radio en reposo.","Check range / radio idle.","Bereich / Funk-Leerlauf pruefen."):st!=W4BAdmin::READY?stateText(st):l("Toque MHz para teclado numerico.","Tap MHz for numeric keypad.","MHz antippen: Zifferntastatur."),invalid||st!=W4BAdmin::READY?AMBER:MUTED,1,448);
 foot(l("GUARDAR","SAVE","SPEICHERN"));
}
void drawFrequencyValue(){
 panel->fillRoundRect(12,77,456,66,8,CARD);label(20,90,440,edit[0]?edit:"---",CYAN,3,true,true);
 text(22,121,invalid?l("Valor invalido: 10 a 2000 MHz","Invalid: 10 to 2000 MHz","Ungueltig: 10 bis 2000 MHz"):l("Use la frecuencia autorizada de su modem.","Use an authorized modem frequency.","Zulaessige Modemfrequenz verwenden."),invalid?AMBER:MUTED,1,430);
}
void drawFrequencyEdit(){
 titleBar(field?l("Frecuencia TX","TX frequency","TX-Frequenz"):l("Frecuencia RX","RX frequency","RX-Frequenz"),l("Ingrese MHz, hasta 6 decimales","Enter MHz, up to 6 decimals","MHz, bis 6 Nachkommastellen"));
 drawFrequencyValue();
 drawKeyboard(W4BKeyboard::Decimal);
 button(12,374,224,42,l("LIMPIAR","CLEAR","LEEREN"));button(244,374,224,42,"OK",true);foot();
}
void drawEditValue(){
 auto*d=editable();if(!d)return;const Field&f=forms[formId].fields[field];unsigned len=strlen(edit),start=len>43?len-43:0;
 char b[45];for(unsigned i=start;i<len;i++)b[i-start]=f.kind==S?'*':edit[i];b[len-start]=0;
 panel->fillRoundRect(12,77,456,66,8,CARD);
 text(22,87,len?b:l("(vacio)","(empty)","(leer)"),INK,2,430);
 char hint[80];if(f.kind==N||f.kind==H)snprintf(hint,sizeof(hint),"%ld .. %ld",long(f.lo),long(f.hi));else snprintf(hint,sizeof(hint),"%u / %ld",len,long(f.hi));
 text(22,119,invalid?l("Valor invalido","Invalid value","Ungueltiger Wert"):hint,invalid?AMBER:MUTED,1,430);
}
W4BKeyboard::Layout fieldLayout(const Field& f){
 using namespace W4BKeyboard;
 return f.kind==H?Hex:f.kind==N?(f.lo<0?Signed:Numeric):alphabet(keyMode);
}
void drawQueryValue(){
 panel->fillRoundRect(12,77,456,66,8,CARD);
 unsigned n=strlen(query),start=n>43?n-43:0; text(22,87,query+start,INK,2,430);
}
void setManualYsf(bool preserve=false){
 auto*d=editable();if(!d||d->form!=F_ysflink)return;
 if(!preserve&&!manualYsf&&(strcmp(d->value[0],"0")||!touchYsfSavedManual())){d->value[1][0]=0;strcpy(d->value[2],"42000");d->value[3][0]=0;}
 strcpy(d->value[0],"0");manualYsf=true;invalid=false;clearYsfTarget();formPage=0;go(ADMIN_FORM);
}
const char* ysfStatusText(int st){
 switch(st){
 case -2:return l("Modo YSF no activo","YSF mode inactive","YSF-Modus inaktiv");
 case -1:return l("Esperando aplicar destino","Waiting for destination","Warte auf Ziel");
 case 1:return l("Esperando red Wi-Fi","Waiting for Wi-Fi","Warte auf WLAN");
 case 2:return l("Host no encontrado (DNS)","Host not found (DNS)","Host nicht gefunden (DNS)");
 case 3:return l("Enlazando: esperando reflector","Linking: waiting for reflector","Verbinde: warte auf Reflektor");
 case 4:return l("Conectado al reflector","Reflector connected","Reflektor verbunden");
 case 5:return l("Sin respuesta del reflector","Reflector not responding","Reflektor antwortet nicht");
 default:return l("Solicitud enviada; esperando enlace","Request sent; waiting for link","Anfrage gesendet; warte auf Link");
 }
}
void drawYsfManual(Draft*d,State st){
 titleBar(manualYsf?l("Reflector YSF manual","Manual YSF reflector","Manueller YSF-Reflektor"):l("Reflector YSF","YSF reflector","YSF-Reflektor"),l("Host IPv4 / DNS y puerto UDP","IPv4 / DNS host and UDP port","IPv4 / DNS Host und UDP-Port"));
 if(d){
  for(unsigned i=1;i<4;i++)row(i-1,tr(forms[formId].fields[i].label),d->value[i][0]?d->value[i]:l("(vacio)","(empty)","(leer)"));
  text(18,252,l("Modo manual (ID 0), el nombre es opcional.","Manual mode (ID 0), name is optional.","Manuell (ID 0), Name optional."),MUTED,1,444);
  text(18,280,invalid?l("Revise host, puerto y datos.","Check host, port and fields.","Host, Port und Daten pruefen."):st==W4BAdmin::READY?l("Edite y pulse CONECTAR.","Edit and tap CONNECT.","Bearbeiten und VERBINDEN antippen."):stateText(st),invalid?AMBER:INK,1,444);
  text(18,310,touchYsfModeActive()?l("Red YSF activa","YSF network active","YSF-Netz aktiv"):l("Si YSF no esta activo, podra activarlo.","If YSF is inactive, you can activate it.","Falls YSF inaktiv, kann es aktiviert werden."),touchYsfModeActive()?GREEN:MUTED,1,444);
  button(12,370,456,48,l("BUSCAR EN LISTA","SEARCH DIRECTORY","LISTE DURCHSUCHEN"),false,CARD,1);foot(l("CONECTAR","CONNECT","VERBINDEN"));return;
 }
 if(st==W4BAdmin::SAVED&&ysfTargetPort){
  int link=touchYsfTargetState(ysfTargetId,ysfTargetHost,ysfTargetPort);
  centered(103,ysfStatusText(link),link==4?GREEN:AMBER,2);
  char address[64];snprintf(address,sizeof address,"%s:%u",ysfTargetHost,ysfTargetPort);
  menuCard(12,157,456,104,link==4?GREEN:CYAN);text(24,170,ysfTargetName[0]?ysfTargetName:ysfTargetHost,INK,2,428);text(24,210,address,CYAN,1,428);
  text(18,292,link==4?l("Enlace confirmado por la red YSF.","Link confirmed by YSF network.","Link vom YSF-Netz bestaetigt."):l("La solicitud no garantiza conexion.","Request does not guarantee connection.","Anfrage garantiert keine Verbindung."),MUTED,1,444);
  button(12,370,456,48,l("OTRO REFLECTOR","ANOTHER REFLECTOR","ANDERER REFLEKTOR"),true,CARD2,1);
 }else text(16,100,failedOpen?l("Editor ocupado / PSRAM baja.","Editor busy / low PSRAM.","Editor belegt / PSRAM knapp."):stateText(st),AMBER,2,448);
 foot();
}
void draw(){
 if(page==ADMIN_HOME){
  titleBar(l("Administracion","Administration","Verwaltung"),l("Seleccione una funcion","Select a function","Funktion auswaehlen"));
  button(12,72,224,54,l("BUSCAR REFLECTOR YSF","FIND YSF REFLECTOR","YSF-REFLEKTOR SUCHEN"),true,CARD2,1);
  button(244,72,224,54,"RADIO TERMINAL",true,CARD2,1);
  const L descriptions[]={{"RAM / red / modem","RAM / net / modem","RAM / Netz / Modem"},{"Indicativo / RF","Callsign / RF","Rufzeichen / HF"},{"YSF, DMR, M17...","YSF, DMR, M17...","YSF, DMR, M17..."},{"Puentes digitales","Digital bridges","Digitalbruecken"},{"Wi-Fi / DNS / NTP","Wi-Fi / DNS / NTP","WLAN / DNS / NTP"},{"MQTT / mensajes","MQTT / messages","MQTT / Nachrichten"},{"Atlas / volumen / LCD","Atlas / volume / LCD","Atlas / Lautstaerke / LCD"},{"OTA / copias / reset","OTA / backups / reset","OTA / Sicherung / Reset"}};
  for(unsigned i=0;i<8;i++){int x=12+(i%2)*232,y=136+(i/2)*62;
   menuCard(x,y,224,55,i==2||i==3?GREEN:i==7?AMBER:CYAN);
   label(x+18,y+8,196,tr(groups[i]),INK,1,false,true);text(x+18,y+32,tr(descriptions[i]),MUTED,1,194);
  }
  button(12,386,224,34,l("FRECUENCIA RF","RF FREQUENCY","HF-FREQUENZ"),true,CARD2,1);
  button(244,386,224,34,l("IDIOMA","LANGUAGE","SPRACHE"),false,CARD,1);
  button(12,430,456,42,l("VOLVER A ATLAS SOLAR","BACK TO SOLAR ATLAS","ZURUECK ZUM SOLARATLAS"),true,CARD2,1);return;
 }
 if(page==ADMIN_LANG){
  titleBar(l("Idioma del panel","Panel language","Menuesprache"),"Espanol / English / Deutsch");
  const char* names[]={"Espanol","English","Deutsch"};
  for(int i=0;i<3;i++)button(12,91+88*i,456,70,names[i],language()==i);
  text(18,370,l("Se guarda para el siguiente arranque.","Saved for the next boot.","Wird fuer den naechsten Start gespeichert."),MUTED,1,446);foot();return;
 }
 if(page==ADMIN_GROUP){
  titleBar(tr(groups[group]),l("Administracion > secciones","Administration > sections","Verwaltung > Bereiche"));
  unsigned total=sectionCount();for(unsigned j=0;j<5;j++){int idx=sectionAt(listPage*5+j);if(idx>=0){
   const auto&sec=sections[idx];unsigned n=0;for(int e:sec.entries){if(e<0)break;n++;}
   char sub[48];if(n)snprintf(sub,sizeof sub,"%u %s",n,l("opciones","options","Optionen"));else snprintf(sub,sizeof sub,"%s",l("Solo navegador / no disponible","Browser only / unavailable","Nur Browser / nicht verfuegbar"));
   row(j,tr(sec.name),sub);
  }}
  pager(listPage,total);foot();return;
 }
 if(page==ADMIN_SECTION){
  auto&s=sections[section];titleBar(tr(s.name),tr(groups[s.group]));
  unsigned total=entryCount();
  for(unsigned j=0;j<5&&itemPage*5+j<total;j++){int e=s.entries[itemPage*5+j];row(j,e>=100?pageName(Page(e-100)):tr(forms[e].label),e>=100?l("Abrir pantalla","Open screen","Ansicht oeffnen"):l("Configurar / ejecutar","Configure / run","Konfigurieren / ausfuehren"));}
  pager(itemPage,total);button(12,398,456,26,l("Abrir seccion en navegador","Open section in browser","Im Browser oeffnen"),false,CARD,1);foot();return;
 }
 if(page==ADMIN_WEB){
  titleBar(tr(sections[section].name),l("Acceso desde otro dispositivo","Access from another device","Zugriff von anderem Geraet"));
  auto addr=softAPActive?WiFi.softAPIP():WiFi.localIP();char b[75];snprintf(b,sizeof b,"http://%s:%u",addr.toString().c_str(),webServerPort);
  text(16,92,l("Conecte a la misma red Wi-Fi.","Connect to the same Wi-Fi.","Mit demselben WLAN verbinden."),INK,1,445);
  label(16,139,448,b,CYAN,2,false,true);text(16,180,sections[section].url,INK,2,448);
  text(16,232,l("Use las credenciales del panel web.","Use web panel credentials.","Web-Zugangsdaten verwenden."),MUTED,1,448);
  text(16,265,l("Archivos, listas y operaciones avanzadas: web.","Files, lists and advanced operations: web.","Dateien, Listen und erweiterte Funktionen: Web."),MUTED,1,448);foot();return;
 }
 if(page==ADMIN_DIR){
  titleBar(formId==F_ysflink?l("Reflectores YSF","YSF reflectors","YSF-Reflektoren"):formId==F_fcslink?l("Salas FCS","FCS rooms","FCS-Raeume"):l("Buscar servidor / reflector","Find server / reflector","Server / Reflektor suchen"),query[0]?query:l("Toque una fila para elegir","Tap a row to select","Zeile zur Auswahl antippen"));
  for(unsigned i=0;i<directory.count;i++){auto&r=directory.rows[i];char sub[120];snprintf(sub,sizeof sub,"%s %s",r.id,r.host);row(i,r.name,sub,r.favorite?"*":(formId==F_lfsdelete&&r.port==1)?"DIR":">");}
  if(dirWaiting)text(16,80,l("Consultando lista...","Reading directory...","Liste wird gelesen..."),MUTED,1);
  else if(!directory.count)text(16,80,directory.status==1?l("Cargando lista...","Loading directory...","Liste wird geladen..."):directory.status==3?l("Error de lista; actualizar","Directory error; refresh","Listenfehler; aktualisieren"):l("Sin resultados","No results","Keine Ergebnisse"),AMBER,1);
  pager(dirPage,directory.total);
  button(12,395,224,31,l("BUSCAR","SEARCH","SUCHEN"));button(244,395,224,31,l("ACTUALIZAR","REFRESH","AKTUALISIEREN"));
  foot(l("MANUAL","MANUAL","MANUELL"));return;
 }
 if(page==ADMIN_QUERY){
  titleBar(l("Buscar","Search","Suchen"),l("Nombre, ID o servidor","Name, ID or host","Name, ID oder Server"));
  drawQueryValue();drawKeyboard(W4BKeyboard::alphabet(keyMode));
  drawKeyboardControls(l("LIMPIAR","CLEAR","LEEREN"),l("BUSCAR","SEARCH","SUCHEN"));foot();return;
 }
 const Form&f=forms[formId];auto st=state();auto*d=editable();if(failedOpen|| (d&&d->form!=formId))d=nullptr;
 if(page==ADMIN_FORM){
  if(formId==F_ysflink&&(manualYsf||(!d&&st==W4BAdmin::SAVED&&ysfTargetPort))){drawYsfManual(d,st);return;}
  if(formId==F_rf&&(formPage==0||!d)){drawRfQuick();return;}
  titleBar(tr(f.label),formId==F_rf?l("Otros ajustes RF","Other RF settings","Weitere HF-Einstellungen"):l("Ajustes compartidos con la web","Shared web settings","Gemeinsame Web-Einstellungen"));
  if(d){
   unsigned offset=formId==F_rf?2:formPage*5;
   for(unsigned j=0;j<5&&offset+j<f.count;j++){unsigned i=offset+j;const Field&k=f.fields[i];const char*val=d->value[i];row(j,tr(k.label),k.kind==S?(val[0]?"********":l("(vacio)","(empty)","(leer)")):k.kind==B?(!strcmp(val,"1")?"ON":"OFF"):val);}
   if(!f.count)centered(150,l("Ejecutar esta accion?","Perform this action?","Aktion ausfuehren?"),AMBER,2);
   if(formId==F_rf)button(12,357,456,35,l("VOLVER A FRECUENCIA","BACK TO FREQUENCY","ZUR FREQUENZ"),true,CARD2,1);else pager(formPage,f.count);
  }
  if(d&&directoryKind()>=0&&!invalid&&st==W4BAdmin::READY)button(12,395,456,29,l("BUSCAR EN LISTA","SEARCH DIRECTORY","LISTE DURCHSUCHEN"),true,CARD,1);
  else text(12,399,failedOpen?l("Editor ocupado / PSRAM insuficiente.","Editor busy / low PSRAM.","Editor belegt / PSRAM knapp."):invalid?l("Revise campos y limites.","Check fields and limits.","Felder und Grenzen pruefen."):stateText(st),st==W4BAdmin::READY||st==W4BAdmin::SAVED?GREEN:AMBER,1,455);
  foot(d?(isLinkForm()?l("CONECTAR","CONNECT","VERBINDEN"):l("GUARDAR","SAVE","SPEICHERN")):nullptr);return;
 }
 if(page==ADMIN_CONFIRM){
  titleBar(tr(f.label),l("Confirmacion","Confirmation","Bestaetigung"));
  centered(111,isLinkForm()?l("Conectar al destino?","Connect to target?","Mit Ziel verbinden?"):l("Aplicar los cambios?","Apply changes?","Aenderungen anwenden?"),AMBER,2);
  text(16,172,l("Solo en reposo, sin OTA.","Only while idle, no OTA.","Nur im Leerlauf, ohne OTA."),MUTED,1);
  text(16,200,l("Se usa la misma configuracion web.","Uses the same web settings.","Gleiche Web-Einstellungen."),MUTED,1);
  if(d&&formId==F_rf){char rx[20],tx[20],line[52];frequencyText(*d,0,rx,sizeof rx);frequencyText(*d,1,tx,sizeof tx);snprintf(line,sizeof line,"RX %s / TX %s MHz",rx,tx);text(16,230,line,INK,1,448);}
  if(d&&(formId==F_lfsdelete||formId==F_backupdelete||formId==F_backupload||formId==F_backupsave))text(16,230,d->value[formId==F_lfsdelete?0:1],INK,1,448);
  if(d&&formId==F_ysflink){char line[96];snprintf(line,sizeof line,"%s  #%s  :%s",d->value[3],d->value[0],d->value[2]);text(16,230,line,CYAN,1,448);text(16,250,d->value[1],MUTED,1,448);}
  if(d&&formId==F_fcslink)text(16,230,d->value[0],CYAN,2,448);
  bool activate=(formId==F_ysflink)&&!touchYsfModeActive();
  button(12,277,456,68,activate?(touchYsfModeSwitching()?l("ACTIVANDO YSF...","ACTIVATING YSF...","AKTIVIERE YSF..."):l("ACTIVAR YSF","ACTIVATE YSF","YSF AKTIVIEREN")):isLinkForm()?l("CONECTAR","CONNECT","VERBINDEN"):l("CONFIRMAR","CONFIRM","BESTAETIGEN"),!activate||!touchYsfModeSwitching());
  if(activate)text(16,365,ysfModeError?l("No se pudo activar; revise radio / OTA.","Cannot activate; check radio / OTA.","Aktivierung fehlgeschlagen; Funk / OTA pruefen."):l("Active YSF; despues pulse CONECTAR.","Activate YSF, then tap CONNECT.","YSF aktivieren, dann VERBINDEN."),ysfModeError?AMBER:MUTED,1,448);
  foot();return;
 }
 if(page==ADMIN_EDIT&&d){
  if(frequencyEdit()){drawFrequencyEdit();return;}
  titleBar(tr(f.fields[field].label),tr(f.label));drawEditValue();
  auto layout=fieldLayout(f.fields[field]);drawKeyboard(layout);
  if(W4BKeyboard::isNumeric(layout))drawNumericControls();else drawKeyboardControls(l("LIMPIAR","CLEAR","LEEREN"));foot();return;
 }
}
void clearEdit(){volatile char*p=edit;for(unsigned i=0;i<sizeof edit;i++)p[i]=0;}
bool inNativeMenu(){return nativeReturn;}
void transition(Page from,Page to){
 if(from==ADMIN_EDIT&&to!=ADMIN_EDIT)clearEdit();
 if(to==WORLD||to==RADIO||to==WIFI||to==CLOCK_VIEW||to==SYSTEM||isPage(to)){nativeReturn=false;nativeDepth=0;}
 else if(nativeReturn&&from>=LIVE_STATUS&&from<=LIVE_MODEM&&to>=LIVE_STATUS&&to<=LIVE_MODEM){if(nativeDepth){nativeTrail[nativeDepth-1]=to;if(nativeDepth==1)nativeEntry=to;}}
 else if(nativeReturn&&!isPage(from)&&to!=OTA&&from!=OTA){
  bool found=false;for(unsigned i=0;i<nativeDepth;i++)if(nativeTrail[i]==to){nativeDepth=i+1;found=true;break;}
  if(!found&&nativeDepth<sizeof(nativeTrail)/sizeof(nativeTrail[0]))nativeTrail[nativeDepth++]=to;
 }
 if(usesDraft(from)&&!usesDraft(to))W4BAdmin::close();
}
bool tap(int x,int y){
 if(!isPage(page)){
  if(nativeReturn&&y>=430&&page!=OTA){
   if(page==nativeEntry){nativeReturn=false;nativeDepth=0;go(nativeParent);return true;}
   // Sensitive editors retain their original cancellation and zeroization handlers.
   if(nativeDepth>1&&page==nativeTrail[nativeDepth-1]&&page!=PASSWORD&&page!=MSG_EDIT&&page!=MSG_BROKER){
    go(nativeTrail[nativeDepth-2]);return true;
   }
  }return false;
 }auto*d=editable();if(failedOpen||(d&&d->form!=formId))d=nullptr;
 if(page==ADMIN_HOME){
  nativeReturn=false;
  if(y>=72&&y<126){if(x<240)quickReflector(ADMIN_HOME);else openNative(TERMINAL,ADMIN_HOME);}
  else if(y>=136&&y<384){unsigned j=(y-136)/62*2+(x>=240);if(j<8&&(y-136)%62<55){group=j;listPage=0;go(ADMIN_GROUP);}}
  else if(y>=386&&y<420){if(x<240)quickFrequency(ADMIN_HOME);else go(ADMIN_LANG);}
  else if(y>=430)go(WORLD);return true;
 }
 if(page==ADMIN_LANG){if(y>=430)go(ADMIN_HOME);else if(y>=91&&y<355){int i=(y-91)/88;if(i<3&&(y-91)%88<70&&waveshareCanRestart())setLanguage(i);full=true;}return true;}
 if(page==ADMIN_GROUP){
  if(y>=430)go(ADMIN_HOME);
  else if(y>=357&&y<392){if(x<122&&listPage)listPage--;else if(x>358&&(listPage+1)*5<sectionCount())listPage++;full=true;}
  else if(y>=72&&y<352){int i=sectionAt(listPage*5+(y-72)/56);if(i>=0){section=i;itemPage=0;go(ADMIN_SECTION);}}return true;
 }
 if(page==ADMIN_SECTION){
  if(y>=430)go(ADMIN_GROUP);
  else if(y>=398&&y<425)go(ADMIN_WEB);
  else if(y>=357&&y<392){if(x<122&&itemPage)itemPage--;else if(x>358&&(itemPage+1)*5<entryCount())itemPage++;full=true;}
  else if(y>=72&&y<352){unsigned i=itemPage*5+(y-72)/56;if(i<entryCount()){int e=sections[section].entries[i];if(e>=100)openNative(Page(e-100));else if(e==F_ysflink||e==F_fcslink||e==F_dstarlink||e==F_m17link||e==F_p25link||e==F_nxdnlink||e==F_dmrtg||e==F_xlxlink)openDirectoryForm(e);else openForm(e);}}return true;
 }
 if(page==ADMIN_WEB){if(y>=430)go(ADMIN_SECTION);return true;}
 if(page==ADMIN_CONFIRM){
  if(y>=430)go(ADMIN_FORM);
  else if(y>=277&&y<345){
   if(formId==F_ysflink&&!touchYsfModeActive()){
    if(!touchYsfModeSwitching())ysfModeError=!touchYsfActivate();
    full=true;return true;
   }
   if(formId==F_ysflink&&d){
    ysfTargetId=strtoul(d->value[0],nullptr,10);ysfTargetPort=strtoul(d->value[2],nullptr,10);
    strlcpy(ysfTargetHost,d->value[1],sizeof ysfTargetHost);strlcpy(ysfTargetName,d->value[3],sizeof ysfTargetName);
   }
   invalid=!waveshareCanRestart()||!submit();go(ADMIN_FORM);
  }return true;
 }
 if(page==ADMIN_DIR){
  if(y>=430){
   if(x<240){go(formId!=F_ysflink||dirFromForm?ADMIN_FORM:formParent);return true;}
   if(formId==F_ysflink)setManualYsf();else go(ADMIN_FORM);return true;
  }
  if(y>=395&&y<427){if(x<240&&!dirWaiting){keyMode=0;go(ADMIN_QUERY);}else if(!dirWaiting){dirPage=0;requestDir(W4BDirectory::Refresh);full=true;}return true;}
  if(dirWaiting)return true;
  if(y>=357&&y<392){if(x<122&&dirPage){--dirPage;requestDir();}else if(x>358&&(dirPage+1)*5<directory.total){++dirPage;requestDir();}full=true;return true;}
  if(y>=72&&y<352){unsigned i=(y-72)/56;if(i<directory.count){if(formId==F_lfsdelete&&directory.rows[i].port==1&&x<410){if(strlen(directory.rows[i].host)>=sizeof query)return true;strlcpy(query,directory.rows[i].host,sizeof query);dirPage=0;requestDir();full=true;}else if(x>=410&&(formId==F_ysflink||formId==F_fcslink)){requestDir(W4BDirectory::Favorite,strtoul(directory.rows[i].id,nullptr,10));full=true;}else selectDir(i);}}return true;
 }
 if(page==ADMIN_QUERY){
  if(y>=430){go(ADMIN_DIR);return true;}
  using namespace W4BKeyboard;size_t n=strlen(query);char c=hit(alphabet(keyMode),x,y);int ctl=control(x,y);
  if(ctl==4){dirPage=0;requestDir();go(ADMIN_DIR);return true;}
  if(ctl==0)c=Shift;else if(ctl==1){keyMode=toggleSymbols(keyMode);full=true;return true;}else if(ctl==2)c=Delete;else if(ctl==3)c=Clear;
  if(c==Shift){keyMode=toggleCase(keyMode);full=true;return true;}
  if(c==Delete){if(n)query[n-1]=0;}else if(c==Clear)query[0]=0;
  else if(c>=32&&n<64){query[n]=c;query[n+1]=0;}else return true;
  drawQueryValue();panel->flushRegion(12,77,456,66);return true;
 }
 if(page==ADMIN_FORM){
  if(formId==F_ysflink&&(manualYsf||(!d&&state()==W4BAdmin::SAVED&&ysfTargetPort))){
   if(y>=430){if(x<240||!d)go(formParent);else submitForm();return true;}
   if(y>=370&&y<418){
    if(d){dirFromForm=true;query[0]=0;dirPage=0;requestDir();go(ADMIN_DIR);}
    else if(state()==W4BAdmin::SAVED){Page parent=formParent;W4BAdmin::close();quickReflector(parent);}
    return true;
   }
   if(d&&y>=72&&y<240&&(y-72)%56<51){
    field=1+(y-72)/56;clearEdit();strlcpy(edit,d->value[field],sizeof edit);keyMode=0;invalid=false;go(ADMIN_EDIT);
   }
   return true;
  }

  if(formId==F_rf&&(formPage==0||!d)){
   if(y>=430){if(x>=240&&d)submitForm();else go(formParent);return true;}
   if(!d){
    if(!failedOpen&&state()==W4BAdmin::SAVED&&y>=313&&y<378){
     if(!waveshareCanRestart()){rfRestartUntil=0;invalid=true;}
     else if(rfRestartUntil&&int32_t(rfRestartUntil-millis())>0){rfRestartUntil=0;invalid=!restartRfNow();}
     else {rfRestartUntil=millis()+8000;invalid=false;}
     full=true;
    }return true;
   }
   invalid=false;
   for(unsigned i=0;i<2;i++){int yy=72+i*85;if(y>=yy+28&&y<yy+71){
    if(x>=94&&x<386){field=i;clearEdit();frequencyText(*d,i,edit,sizeof edit);go(ADMIN_EDIT);}
    else if((x>=20&&x<85)||(x>=395&&x<460)){
     uint32_t hz=strtoul(d->value[i],nullptr,10);
     if(W4BRfEntry::adjust(hz,rfStep,x>=395))setHz(*d,i,hz);else invalid=true;full=true;
    }return true;
   }}
   if(y>=245&&y<287){rfStep=(rfStep+1)%W4BRfEntry::STEP_COUNT;full=true;}
   else if(y>=293&&y<335){unsigned i=x<240?0:1;setHz(*d,i,strtoul(d->value[1-i],nullptr,10));full=true;}
   else if(y>=342&&y<387){formPage=1;full=true;}return true;
  }
  if(d&&directoryKind()>=0&&y>=395&&y<425){dirFromForm=true;query[0]=0;if(formId==F_lfsdelete)strlcpy(query,"/",sizeof query);dirPage=0;requestDir();go(ADMIN_DIR);return true;}
  if(y>=430){if(x<240||!d)go(formParent);else submitForm();return true;}
  if(!d)return true;
  if(y>=357&&y<392){if(formId==F_rf)formPage=0;else if(x<122&&formPage)formPage--;else if(x>358&&(formPage+1)*5<forms[formId].count)formPage++;full=true;}
  else if(y>=72&&y<352){unsigned i=(formId==F_rf?2:formPage*5)+(y-72)/56;if(i<forms[formId].count){field=i;auto&f=forms[formId].fields[i];invalid=false;
   if(f.kind==R)return true;
   if(f.kind==B){strcpy(d->value[i],!strcmp(d->value[i],"1")?"0":"1");full=true;}
   else {if(formId==F_ysflink&&i>0){strcpy(d->value[0],"0");manualYsf=true;}clearEdit();if(f.kind!=S)strlcpy(edit,d->value[i],sizeof edit);keyMode=0;go(ADMIN_EDIT);}
  }}return true;
 }
 if(page==ADMIN_EDIT){
  if(!d){go(ADMIN_FORM);return true;}
  if(y>=430){invalid=false;go(ADMIN_FORM);return true;}
  if(frequencyEdit()){
   size_t n=strlen(edit);char c=W4BKeyboard::hit(W4BKeyboard::Decimal,x,y);
   if(c){
    if(c==W4BKeyboard::Delete){if(n)edit[n-1]=0;}
    else if(n<11&&(c!='.'||!strchr(edit,'.'))){edit[n]=c;edit[n+1]=0;}
    invalid=false;drawFrequencyValue();panel->flushRegion(12,77,456,66);return true;
   }
   if(y>=374&&y<416){if(x<240){clearEdit();invalid=false;drawFrequencyValue();panel->flushRegion(12,77,456,66);}
    else {uint32_t hz;if(W4BRfEntry::parseMHz(edit,hz)){setHz(*d,field,hz);invalid=false;go(ADMIN_FORM);}else{invalid=true;drawFrequencyValue();panel->flushRegion(12,77,456,66);}}}
   return true;
  }
  using namespace W4BKeyboard;const auto&f=forms[formId].fields[field];unsigned n=strlen(edit);
  auto layout=fieldLayout(f);bool numeric=isNumeric(layout);char c=hit(layout,x,y);int ctl=numeric?numericControl(x,y):control(x,y);
  if(ctl==(numeric?2:4)){
   if(validate(f,edit)){strlcpy(d->value[field],edit,sizeof d->value[field]);invalid=false;go(ADMIN_FORM);}
   else{invalid=true;drawEditValue();panel->flushRegion(12,77,456,66);}return true;
  }
  if(!numeric&&ctl==0)c=Shift;else if(!numeric&&ctl==1){keyMode=toggleSymbols(keyMode);full=true;return true;}
  else if(ctl==(numeric?1:2))c=Delete;else if(ctl==(numeric?0:3))c=Clear;
  if(c==Shift){keyMode=toggleCase(keyMode);full=true;return true;}
  unsigned limit=f.kind==N?11:f.kind==H?3:unsigned(f.hi);
  if(c==Delete){if(n)edit[n-1]=0;}else if(c==Clear)clearEdit();
  else if(c>=32&&n<limit&&n<MAX_VALUE&&(c!='-'||!numeric||n==0)){edit[n]=c;edit[n+1]=0;}else return true;
  invalid=false;drawEditValue();panel->flushRegion(12,77,456,66);return true;
 }
 return true;
}
void poll(){
 if(!isPage(page))return;
 if(launchDirectory&&page==ADMIN_FORM){auto st=state();if(st==W4BAdmin::READY&&editable()&&editable()->form==formId){launchDirectory=false;query[0]=0;dirPage=0;requestDir();go(ADMIN_DIR);}else if(st!=W4BAdmin::LOADING&&st!=W4BAdmin::CLOSED)launchDirectory=false;}
 if(dirWaiting&&W4BDirectory::result(directory)){dirWaiting=false;dirTick=millis();if(dirRetry&&page==ADMIN_DIR){dirRetry=false;requestDir();}else dirRetry=false;if(page==ADMIN_DIR)full=true;}
 if(page==ADMIN_DIR&&!dirWaiting&&directory.status==1&&millis()-dirTick>1500){requestDir();dirTick=millis();full=true;}
 if(formId==F_ysflink&&(page==ADMIN_FORM||page==ADMIN_CONFIRM)&&millis()-ysfStatusAt>=500){
  ysfStatusAt=millis();uint8_t mode=touchYsfModeActive()?2:touchYsfModeSwitching()?1:0;
  if(mode!=ysfModeSeen){ysfModeSeen=mode;full=true;}
  if(state()==W4BAdmin::SAVED&&ysfTargetPort){int link=touchYsfTargetState(ysfTargetId,ysfTargetHost,ysfTargetPort);if(link!=ysfStatusSeen){ysfStatusSeen=link;full=true;}}
 }
 auto st=state();if(st!=seen){seen=st;if(formId==F_rf&&st==W4BAdmin::SAVED)formPage=0;if(page==ADMIN_FORM||page==ADMIN_CONFIRM)full=true;}
 if(rfRestartUntil&&int32_t(rfRestartUntil-millis())<=0){rfRestartUntil=0;if(page==ADMIN_FORM&&formId==F_rf)full=true;}
 uint8_t lang=language();if(lang!=oldLang){oldLang=lang;full=true;}
}
}
