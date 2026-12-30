// Static form descriptions: no String objects or heap allocations at boot.
#include "src/display/w4b_touch_admin.h"
#include "src/mmdvm/mmdvm_ysf.h"
#include "src/mmdvm/mmdvm_dstar.h"
#include "src/mmdvm/mmdvm_m17.h"
#include "src/mmdvm/mmdvm_p25.h"
#include "src/mmdvm/mmdvm_nxdn.h"
#include "src/mmdvm/mmdvm_dmr2ysf.h"
#include "src/mmdvm/mmdvm_dmr2nxdn.h"
#include "src/mmdvm/mmdvm_ysf2dmr.h"
#include "src/mmdvm/mmdvm_nxdn2dmr.h"
#include "src/services/service_telegram.h"
#include "src/services/system_espnow.h"
extern bool cwidAtBoot;
extern bool cwidEnabled;
extern uint8_t cwidIntervalMin;
extern String dapnetAuthKey;
extern String dapnetNodeCs;
extern uint16_t dapnetPort;
extern uint32_t dapnetRic;
extern String dapnetServer;
extern uint8_t dmrColorCode;
extern String dmrPassword;
extern uint16_t dmrPort;
extern uint8_t dmrRfPower;
extern uint32_t dmrRxFreq;
extern String dmrServer;
extern bool dmrServerEspNow;
extern uint32_t dmrTxFreq;
extern bool dnsFallbackEnabled;
extern String dnsFallbackIp;
extern String hampagerPassword;
extern String hampagerTxGroup;
extern String hampagerUser;
extern String hotspotCallsign;
extern String hotspotDescription;
extern int hotspotHeight;
extern String hotspotLatitude;
extern String hotspotLocation;
extern String hotspotLongitude;
extern String hotspotSuffix;
extern String hotspotUrl;
extern bool mdnsEnabled;
extern String mdnsHostname;
extern int32_t mmdvmRxOffset;
extern int32_t mmdvmTxOffset;
extern String mqttBroker;
extern String mqttCommandToken;
extern bool mqttEnabled;
extern bool mqttHardwareInfoLog;
extern String mqttHardwareTopic;
extern String mqttLogsTopic;
extern String mqttPassword;
extern uint16_t mqttPort;
extern uint16_t mqttSendHardwareInfo;
extern String mqttStatusTopic;
extern String mqttSubscribeTopic;
extern String mqttUser;
extern int32_t ntpDaylightOffsetSec;
extern bool ntpEnabled;
extern int32_t ntpGmtOffsetSec;
extern String ntpServer;
extern uint32_t ntpSyncIntervalMs;
extern String ntpTimezone;
extern String pocsagBlacklist;
extern uint32_t pocsagFrequency;
extern bool pocsagServerEspNow;
extern String pocsagWhitelist;
extern uint16_t rfTotSeconds;
extern bool telegramEnabled;
extern String userCallsign;
extern uint32_t userDmrId;
extern uint8_t userDmrSsid;
extern String wgAllowedIps;
extern String wgDns;
extern bool wgEnabled;
extern String wgEndpoint;
extern uint16_t wgEndpointPort;
extern String wgLocalIp;
extern String wgPrivateKey;
extern String wgPublicKey;
extern uint8_t wifiApChannel;
extern String wifiApPassword;
extern String wifiApSsid;
extern uint8_t wifiMaxRetries;
extern bool dmrSingleTg,dmrTalkerAlias,dmrSelfOnly,modePocsagEnabled,dapnetEnabled;
#include "src/system/system_dirgate.h"
extern String dmrXlxNum;
extern uint8_t dmrXlxModuleWanted;
extern uint32_t dmrLinkedTg[3];
extern bool webEnabled, mmdvmDebug, fwBannerEnabled;
extern uint16_t webServerPort;
extern uint8_t fwCheckHours;
extern String webUsername,webPassword;
extern int mmdvmRxPin,mmdvmTxPin,mmdvmBootPin,mmdvmResetPin,mmdvmWakeupPin,mmdvmBaudrate;
namespace W4BAdmin {
static const Field fields_station[] = {
 {"callsign",{"Indicativo","Callsign","Rufzeichen"},T,3,10,[]()->String{return String(userCallsign);}},
 {"dmrid",{"DMR ID","DMR ID","DMR ID"},N,1,9999999,[]()->String{return String(userDmrId);}},
 {"ssid",{"SSID DMR","DMR SSID","DMR SSID"},N,0,99,[]()->String{return String(userDmrSsid);}},
};
static const Field fields_hotspot[] = {
 {"hs_callsign",{"Indicativo","Callsign","Rufzeichen"},T,0,10,[]()->String{return String(hotspotCallsign);}},
 {"hs_suffix",{"Sufijo","Suffix","Suffix"},T,0,12,[]()->String{return String(hotspotSuffix);}},
 {"hs_latitude",{"Latitud","Latitude","Breitengrad"},T,0,16,[]()->String{return String(hotspotLatitude);}},
 {"hs_longitude",{"Longitud","Longitude","Laengengrad"},T,0,16,[]()->String{return String(hotspotLongitude);}},
 {"hs_height",{"Altura (m)","Height (m)","Hoehe (m)"},N,-500,10000,[]()->String{return String(hotspotHeight);}},
 {"hs_location",{"Ubicacion","Location","Standort"},T,0,96,[]()->String{return String(hotspotLocation);}},
 {"hs_desc",{"Descripcion","Description","Beschreibung"},T,0,96,[]()->String{return String(hotspotDescription);}},
 {"hs_url",{"URL","URL","URL"},T,0,96,[]()->String{return String(hotspotUrl);}},
};
static const Field fields_rf[] = {
 {"rxfreq",{"RX (Hz)","RX (Hz)","RX (Hz)"},N,10000000,2000000000,[]()->String{return String(dmrRxFreq);}},
 {"txfreq",{"TX (Hz)","TX (Hz)","TX (Hz)"},N,10000000,2000000000,[]()->String{return String(dmrTxFreq);}},
 {"colorcode",{"Color code","Color code","Farbcode"},N,0,15,[]()->String{return String(dmrColorCode);}},
 {"rfpower",{"Potencia (0-255)","Power (0-255)","Leistung (0-255)"},N,0,255,[]()->String{return String(dmrRfPower);}},
 {"rxoffset",{"Correccion RX (Hz)","RX offset (Hz)","RX-Korrektur (Hz)"},N,-100000,100000,[]()->String{return String(mmdvmRxOffset);}},
 {"txoffset",{"Correccion TX (Hz)","TX offset (Hz)","TX-Korrektur (Hz)"},N,-100000,100000,[]()->String{return String(mmdvmTxOffset);}},
 {"tot",{"Limite TX (s)","TX timeout (s)","TX-Limit (s)"},N,0,3600,[]()->String{return String(rfTotSeconds);}},
};
static const Field fields_dmr[] = {
 {"source",{"Fuente: dmr/espnow","Source: dmr/espnow","Quelle: dmr/espnow"},T,3,6,[]()->String{return String((dmrServerEspNow?"espnow":"dmr"));}},
 {"server",{"Servidor","Server","Server"},T,0,96,[]()->String{return String(dmrServer);}},
 {"password",{"Clave DMR","DMR password","DMR-Passwort"},S,0,96,[]()->String{return String(dmrPassword);}},
 {"port",{"Puerto","Port","Port"},N,1,65535,[]()->String{return String(dmrPort);}},
 {"rxfreq",{"RX (Hz)","RX (Hz)","RX (Hz)"},N,10000000,2000000000,[]()->String{return String(dmrRxFreq);}},
 {"txfreq",{"TX (Hz)","TX (Hz)","TX (Hz)"},N,10000000,2000000000,[]()->String{return String(dmrTxFreq);}},
 {"colorcode",{"Color code","Color code","Farbcode"},N,0,15,[]()->String{return String(dmrColorCode);}},
 {"rfpower",{"Potencia (0-255)","Power (0-255)","Leistung (0-255)"},N,0,255,[]()->String{return String(dmrRfPower);}},
};
static const Field fields_cwid[] = {
 {"enabled",{"Activar","Enabled","Aktiv"},B,0,1,[]()->String{return String(cwidEnabled);}},
 {"interval",{"Intervalo (min)","Interval (min)","Intervall (min)"},N,1,60,[]()->String{return String(cwidIntervalMin);}},
 {"boot",{"Al iniciar","At boot","Beim Start"},B,0,1,[]()->String{return String(cwidAtBoot);}},
};
static const Field fields_ysf[] = {
 {"suffix",{"Sufijo","Suffix","Suffix"},T,0,4,[]()->String{return String(ysfSettings.suffix);}},
 {"hang",{"Espera (s)","Hang (s)","Haltezeit (s)"},N,0,20,[]()->String{return String(ysfSettings.hang);}},
 {"txl",{"Nivel TX","TX level","TX-Pegel"},N,0,255,[]()->String{return String(ysfSettings.txLevel);}},
 {"lodev",{"Baja desviacion","Low deviation","Kleiner Hub"},B,0,1,[]()->String{return String(ysfSettings.lowDev);}},
 {"autolink",{"Auto enlace","Auto link","Auto-Verbindung"},B,0,1,[]()->String{return String(ysfSettings.autoLink);}},
};
static const Field fields_ysflink[] = {
 {"id",{"ID (0 = manual)","ID (0 = manual)","ID (0 = manuell)"},N,0,999999,[]()->String{return String((ysfSettings.net==0?ysfSettings.reflId:0));}},
 {"host",{"Host manual","Manual host","Manueller Host"},T,0,47,[]()->String{return String(ysfSettings.reflHost);}},
 {"port",{"Puerto","Port","Port"},N,1,65535,[]()->String{return String((ysfSettings.reflPort?ysfSettings.reflPort:42000));}},
 {"name",{"Nombre (manual)","Name (manual)","Name (manuell)"},T,0,16,[]()->String{return String(ysfSettings.reflName);}},
};
static const Field fields_dstar[] = {
 {"module",{"Modulo local A-Z","Local module A-Z","Lokales Modul A-Z"},T,1,1,[]()->String{return String(dstarSettings.module);}},
 {"suffix",{"Sufijo","Suffix","Suffix"},T,0,4,[]()->String{return String(dstarSettings.suffix);}},
 {"txl",{"Nivel TX","TX level","TX-Pegel"},N,0,255,[]()->String{return String(dstarSettings.txLevel);}},
 {"autolink",{"Auto enlace","Auto link","Auto-Verbindung"},B,0,1,[]()->String{return String(dstarSettings.autoLink);}},
 {"replies",{"Respuesta RF","RF replies","RF-Antworten"},B,0,1,[]()->String{return String(dstarSettings.replies);}},
};
static const Field fields_dstarlink[] = {
 {"name",{"Reflector","Reflector","Reflektor"},T,6,6,[]()->String{return String(dstarSettings.reflName);}},
 {"module",{"Modulo A-Z","Module A-Z","Modul A-Z"},T,1,1,[]()->String{return String(dstarSettings.reflModule);}},
 {"host",{"Host opcional","Optional host","Optionaler Host"},T,0,39,[]()->String{return String(dstarSettings.host);}},
};
static const Field fields_m17[] = {
 {"suffix",{"Sufijo","Suffix","Suffix"},T,0,1,[]()->String{return String(m17Settings.suffix);}},
 {"txl",{"Nivel TX","TX level","TX-Pegel"},N,0,255,[]()->String{return String(m17Settings.txLevel);}},
 {"autolink",{"Auto enlace","Auto link","Auto-Verbindung"},B,0,1,[]()->String{return String(m17Settings.autoLink);}},
};
static const Field fields_m17link[] = {
 {"name",{"Reflector","Reflector","Reflektor"},T,5,7,[]()->String{return String(m17Settings.reflName);}},
 {"module",{"Modulo A-Z","Module A-Z","Modul A-Z"},T,1,1,[]()->String{return String(m17Settings.reflModule);}},
 {"host",{"Host opcional","Optional host","Optionaler Host"},T,0,39,[]()->String{return String(m17Settings.host);}},
 {"port",{"Puerto","Port","Port"},N,1,65535,[]()->String{return String((m17Settings.port?m17Settings.port:17000));}},
};
static const Field fields_p25[] = {
 {"code",{"NAC hexadecimal","NAC hex","NAC hex"},H,0,4095,[]()->String{return String(String(p25Link.s.code,HEX));}},
 {"hang",{"Espera (s)","Hang (s)","Haltezeit (s)"},N,0,20,[]()->String{return String(p25Link.s.hang);}},
 {"txl",{"Nivel TX","TX level","TX-Pegel"},N,0,255,[]()->String{return String(p25Link.s.txLevel);}},
 {"autolink",{"Auto enlace","Auto link","Auto-Verbindung"},B,0,1,[]()->String{return String(p25Link.s.autoLink);}},
 {"follow",{"Seguir RF","Follow RF","RF folgen"},B,0,1,[]()->String{return String(p25Link.s.followRf);}},
};
static const Field fields_p25link[] = {
 {"tg",{"TG","TG","TG"},N,1,65535,[]()->String{return String(p25Link.s.reflId);}},
 {"host",{"Host opcional","Optional host","Optionaler Host"},T,0,47,[]()->String{return String(p25Link.s.reflHost);}},
 {"port",{"Puerto","Port","Port"},N,1,65535,[]()->String{return String((p25Link.s.reflPort?p25Link.s.reflPort:41000));}},
};
static const Field fields_nxdn[] = {
 {"code",{"RAN","RAN","RAN"},N,0,63,[]()->String{return String(nxdnLink.s.code);}},
 {"hang",{"Espera (s)","Hang (s)","Haltezeit (s)"},N,0,20,[]()->String{return String(nxdnLink.s.hang);}},
 {"txl",{"Nivel TX","TX level","TX-Pegel"},N,0,255,[]()->String{return String(nxdnLink.s.txLevel);}},
 {"autolink",{"Auto enlace","Auto link","Auto-Verbindung"},B,0,1,[]()->String{return String(nxdnLink.s.autoLink);}},
 {"follow",{"Seguir RF","Follow RF","RF folgen"},B,0,1,[]()->String{return String(nxdnLink.s.followRf);}},
};
static const Field fields_nxdnlink[] = {
 {"tg",{"TG","TG","TG"},N,1,65535,[]()->String{return String(nxdnLink.s.reflId);}},
 {"host",{"Host opcional","Optional host","Optionaler Host"},T,0,47,[]()->String{return String(nxdnLink.s.reflHost);}},
 {"port",{"Puerto","Port","Port"},N,1,65535,[]()->String{return String((nxdnLink.s.reflPort?nxdnLink.s.reflPort:41400));}},
};
static const Field fields_ysf2dmr[] = {
 {"tg",{"TG","TG","TG"},N,1,16776415,[]()->String{return String(ysf2dmrTg);}},
};
static const Field fields_nxdn2dmr[] = {
 {"tg",{"TG","TG","TG"},N,1,16776415,[]()->String{return String(nxdn2dmrTg);}},
};
static const Field fields_dmr2ysf[] = {
 {"tg",{"TG","TG","TG"},N,1,16776415,[]()->String{return String(dmr2ysfRadioTg);}},
};
static const Field fields_dmr2nxdn[] = {
 {"tg",{"TG","TG","TG"},N,1,16776415,[]()->String{return String(dmr2nxdnRadioTg);}},
};
static const Field fields_nxdnid[] = {
 {"id",{"ID (0 = auto)","ID (0 = auto)","ID (0 = auto)"},N,0,65519,[]()->String{return String(dmr2nxdnNxdnId());}},
};
static const Field fields_pocsag[] = {
 {"pocsag_freq",{"Frecuencia (Hz)","Frequency (Hz)","Frequenz (Hz)"},N,10000000,2000000000,[]()->String{return String(pocsagFrequency);}},
 {"pocsag_espnow",{"UniversalMesh","UniversalMesh","UniversalMesh"},B,0,1,[]()->String{return String(pocsagServerEspNow);}},
 {"dapnet_server",{"Servidor","Server","Server"},T,0,96,[]()->String{return String(dapnetServer);}},
 {"dapnet_port",{"Puerto","Port","Port"},N,1,65535,[]()->String{return String(dapnetPort);}},
 {"dapnet_cs",{"Indicativo nodo","Node callsign","Knoten-Rufzeichen"},T,0,16,[]()->String{return String(dapnetNodeCs);}},
 {"dapnet_key",{"Clave","Auth key","Schluessel"},S,0,96,[]()->String{return String(dapnetAuthKey);}},
 {"dapnet_ric",{"RIC","RIC","RIC"},N,0,2097151,[]()->String{return String(dapnetRic);}},
 {"pocsag_wlist",{"Lista blanca","Allow list","Positivliste"},T,0,96,[]()->String{return String(pocsagWhitelist);}},
 {"pocsag_blist",{"Lista negra","Block list","Negativliste"},T,0,96,[]()->String{return String(pocsagBlacklist);}},
};
static const Field fields_hampager[] = {
 {"hp_user",{"Usuario","Username","Benutzer"},T,0,96,[]()->String{return String(hampagerUser);}},
 {"hp_pass",{"Clave","Password","Passwort"},S,0,96,[]()->String{return String(hampagerPassword);}},
 {"hp_txg",{"Grupo TX","TX group","TX-Gruppe"},T,0,96,[]()->String{return String(hampagerTxGroup);}},
};
static const Field fields_network[] = {
 {"mdns",{"mDNS","mDNS","mDNS"},B,0,1,[]()->String{return String(mdnsEnabled);}},
 {"hostname",{"Nombre equipo","Hostname","Hostname"},T,3,63,[]()->String{return String(mdnsHostname);}},
 {"dnsfallback",{"DNS alternativo","Fallback DNS","Ersatz-DNS"},B,0,1,[]()->String{return String(dnsFallbackEnabled);}},
 {"dnsfallbackip",{"IP DNS","DNS IP","DNS-IP"},T,0,45,[]()->String{return String(dnsFallbackIp);}},
};
static const Field fields_time[] = {
 {"ntpenabled",{"Activar NTP","Enable NTP","NTP aktiv"},B,0,1,[]()->String{return String(ntpEnabled);}},
 {"server",{"Servidor NTP","NTP server","NTP-Server"},T,3,96,[]()->String{return String(ntpServer);}},
 {"gmt",{"GMT (s)","GMT (s)","GMT (s)"},N,-50400,50400,[]()->String{return String(ntpGmtOffsetSec);}},
 {"dst",{"Verano (s)","DST (s)","Sommerzeit (s)"},N,-7200,7200,[]()->String{return String(ntpDaylightOffsetSec);}},
 {"sync",{"Intervalo (ms)","Interval (ms)","Intervall (ms)"},N,60000,86400000,[]()->String{return String(ntpSyncIntervalMs);}},
 {"tz",{"Zona POSIX","POSIX timezone","POSIX-Zeitzone"},T,0,60,[]()->String{return String(ntpTimezone);}},
};
static const Field fields_ap[] = {
 {"ssid",{"SSID","SSID","SSID"},T,3,32,[]()->String{return String(wifiApSsid);}},
 {"password",{"Clave Wi-Fi","Wi-Fi password","WLAN-Passwort"},S,8,63,[]()->String{return String(wifiApPassword);}},
 {"channel",{"Canal","Channel","Kanal"},N,1,13,[]()->String{return String(wifiApChannel);}},
 {"retries",{"Reintentos","Retries","Versuche"},N,1,20,[]()->String{return String(wifiMaxRetries);}},
};
static const Field fields_wg[] = {
 {"enabled",{"Activar","Enabled","Aktiv"},B,0,1,[]()->String{return String(wgEnabled);}},
};
static const Field fields_wgconfig[] = {
 {"local_ip",{"IP local","Local IP","Lokale IP"},T,1,64,[]()->String{return String(wgLocalIp);}},
 {"private_key",{"Clave privada","Private key","Privater Schluessel"},S,44,44,[]()->String{return String(wgPrivateKey);}},
 {"public_key",{"Clave publica","Public key","Oeffentlicher Schluessel"},S,44,44,[]()->String{return String(wgPublicKey);}},
 {"endpoint",{"Servidor","Endpoint","Endpunkt"},T,1,96,[]()->String{return String(wgEndpoint);}},
 {"port",{"Puerto","Port","Port"},N,1,65535,[]()->String{return String(wgEndpointPort);}},
 {"dns",{"DNS","DNS","DNS"},T,0,96,[]()->String{return String(wgDns);}},
 {"allowed_ips",{"IPs permitidas","Allowed IPs","Erlaubte IPs"},T,0,96,[]()->String{return String(wgAllowedIps);}},
};
static const Field fields_mesh[] = {
 {"sender",{"Emisor","Sender","Sender"},B,0,1,[]()->String{return String(espnowSenderEnabled);}},
 {"debug",{"Depuracion","Debug","Debug"},B,0,1,[]()->String{return String(espnowDebug);}},
};
static const Field fields_meshmodes[] = {
 {"dmr",{"DMR","DMR","DMR"},B,0,1,[]()->String{return String(espnowDmrEnabled);}},
 {"pocsag",{"POCSAG","POCSAG","POCSAG"},B,0,1,[]()->String{return String(espnowPocsagEnabled);}},
 {"hops",{"Saltos","Hops","Spruenge"},N,0,4,[]()->String{return String(espnowDmrHops);}},
};
static const Field fields_mqtt[] = {
 {"enabled",{"Activar","Enabled","Aktiv"},B,0,1,[]()->String{return String(mqttEnabled);}},
};
static const Field fields_mqttbroker[] = {
 {"broker",{"Servidor","Broker","Broker"},T,3,96,[]()->String{return String(mqttBroker);}},
 {"port",{"Puerto","Port","Port"},N,1,65535,[]()->String{return String(mqttPort);}},
};
static const Field fields_mqttauth[] = {
 {"user",{"Usuario","Username","Benutzer"},T,0,96,[]()->String{return String(mqttUser);}},
 {"pass",{"Clave","Password","Passwort"},S,0,96,[]()->String{return String(mqttPassword);}},
};
static const Field fields_mqtttopics[] = {
 {"status",{"Estado","Status","Status"},T,0,96,[]()->String{return String(mqttStatusTopic);}},
 {"logs",{"Registros","Logs","Protokolle"},T,0,96,[]()->String{return String(mqttLogsTopic);}},
 {"hw",{"Hardware","Hardware","Hardware"},T,0,96,[]()->String{return String(mqttHardwareTopic);}},
 {"sub",{"Suscripcion","Subscription","Abonnement"},T,0,96,[]()->String{return String(mqttSubscribeTopic);}},
};
static const Field fields_mqttadvanced[] = {
 {"interval",{"Intervalo","Interval","Intervall"},N,5,3600,[]()->String{return String(mqttSendHardwareInfo);}},
 {"hwlog",{"Registro hardware","Hardware log","Hardware-Protokoll"},B,0,1,[]()->String{return String(mqttHardwareInfoLog);}},
};
static const Field fields_mqtttoken[] = {
 {"token",{"Token","Token","Token"},S,0,96,[]()->String{return String(mqttCommandToken);}},
};
static const Field fields_telegram[] = {
 {"enabled",{"Activar","Enabled","Aktiv"},B,0,1,[]()->String{return String(telegramEnabled);}},
};
static const Field fields_telegrambot[] = {
 {"token",{"Token","Token","Token"},S,10,96,[]()->String{return String(telegramBotToken);}},
 {"chatid",{"Chat ID","Chat ID","Chat-ID"},T,1,32,[]()->String{return String(telegramChatId);}},
};
static const Field fields_telegramric[] = {
 {"ric_en",{"Activar","Enabled","Aktiv"},B,0,1,[]()->String{return String(telegramRicForwardEnabled);}},
 {"ric_list",{"Lista RIC","RIC list","RIC-Liste"},T,0,96,[]()->String{return String(telegramRicList);}},
 {"cooldown",{"Pausa (s)","Cooldown (s)","Pause (s)"},N,0,65535,[]()->String{return String(telegramRicCooldown);}},
};
static const Field fields_single[]={{"on",{"Un TG a la vez","One TG at a time","Eine TG gleichzeitig"},B,0,1,[]()->String{return String(dmrSingleTg);}}};
static const Field fields_ta[]={{"on",{"Talker Alias","Talker Alias","Talker Alias"},B,0,1,[]()->String{return String(dmrTalkerAlias);}}};
static const Field fields_self[]={{"on",{"Solo ID propio","Self only","Nur eigene ID"},B,0,1,[]()->String{return String(dmrSelfOnly);}}};
static const Field fields_pager[]={{"mode",{"Servicio","Service","Dienst"},R,0,8,[]()->String{return "pocsag";}},{"enable",{"Activar","Enabled","Aktiv"},B,0,1,[]()->String{return String(modePocsagEnabled);}}};
static const Field fields_dapnet[]={{"mode",{"Servicio","Service","Dienst"},R,0,8,[]()->String{return "dapnet";}},{"enable",{"Activar","Enabled","Aktiv"},B,0,1,[]()->String{return String(dapnetEnabled);}}};
static const Field fields_fcslink[]={{"room",{"Sala FCS","FCS room","FCS-Raum"},N,100,99999,[]()->String{return String(ysfSettings.net==YSF_NET_FCS?ysfSettings.reflId:100);}}};
static const Field fields_pause[]={{"on",{"Pausar DMR","Pause DMR","DMR pausieren"},B,0,1,[]()->String{return String(dirGatePauseDmr());}}};
static const Field fields_security[]={
 {"webenabled",{"Autenticacion web","Web authentication","Web-Anmeldung"},B,0,1,[]()->String{return String(webEnabled);}},
 {"port",{"Puerto web","Web port","Web-Port"},N,1,65535,[]()->String{return String(webServerPort);}},
 {"username",{"Usuario","Username","Benutzer"},T,1,64,[]()->String{return webUsername;}},
 {"password",{"Clave","Password","Passwort"},S,1,96,[]()->String{return webPassword;}}};
static const Field fields_modemdebug[]={
 {"rxpin",{"rxpin","rxpin","rxpin"},R,0,12,[]()->String{return String(mmdvmRxPin);}},
 {"txpin",{"txpin","txpin","txpin"},R,0,12,[]()->String{return String(mmdvmTxPin);}},
 {"bootpin",{"bootpin","bootpin","bootpin"},R,0,12,[]()->String{return String(mmdvmBootPin);}},
 {"resetpin",{"resetpin","resetpin","resetpin"},R,0,12,[]()->String{return String(mmdvmResetPin);}},
 {"wakeuppin",{"wakeuppin","wakeuppin","wakeuppin"},R,0,12,[]()->String{return String(mmdvmWakeupPin);}},
 {"baudrate",{"baudrate","baudrate","baudrate"},R,0,12,[]()->String{return String(mmdvmBaudrate);}},
 {"debug",{"Depuracion","Debug","Debug"},B,0,1,[]()->String{return String(mmdvmDebug);}}};
static const Field fields_fwbanner[]={
 {"on",{"Avisos de firmware","Firmware notices","Firmware-Hinweise"},B,0,1,[]()->String{return String(fwBannerEnabled);}},
 {"hours",{"Horas (0/6/12/24)","Hours (0/6/12/24)","Stunden (0/6/12/24)"},N,0,24,[]()->String{return String(fwCheckHours);}}};
static const Field fields_snapshot[]={
 {"storage",{"Memoria interna","Internal flash","Interner Flash"},R,0,8,[]()->String{return "flash";}},
 {"name",{"Nombre de copia","Backup name","Sicherungsname"},T,1,32,[]()->String{return "";}}};
static const Field fields_lfspath[]={{"path",{"Ruta absoluta","Absolute path","Absoluter Pfad"},T,2,96,[]()->String{return "";}}};
static const Field fields_xlx[]={
 {"num",{"Reflector XLX","XLX reflector","XLX-Reflektor"},T,3,3,[]()->String{return dmrXlxNum;}},
 {"module",{"Modulo A-Z","Module A-Z","Modul A-Z"},T,1,1,[]()->String{return String(char(dmrXlxModuleWanted?dmrXlxModuleWanted:'A'));}}};
static const Field fields_dmrtg[]={{"tg",{"Grupo TG","Talkgroup","Sprechgruppe"},N,1,16776415,[]()->String{return String(dmrLinkedTg[2]?dmrLinkedTg[2]:9);}}};
const Form forms[FORM_COUNT]={
 {"/api/save-station",{"Identidad","Station identity","Stationsdaten"},fields_station,3},
 {"/api/save-hotspot",{"Datos del hotspot","Hotspot details","Hotspot-Daten"},fields_hotspot,8},
 {"/api/save-rf-settings",{"Frecuencias y potencia","RF and power","Frequenz und Leistung"},fields_rf,7},
 {"/api/save-dmr-network",{"Servidor DMR","DMR server","DMR-Server"},fields_dmr,8},
 {"/api/save-cwid-settings",{"Baliza CW","CW ID","CW-Kennung"},fields_cwid,3},
 {"/api/ysf-settings",{"Parametros YSF","YSF settings","YSF-Einstellungen"},fields_ysf,5},
 {"/api/ysf-link",{"Conectar reflector YSF","Connect YSF reflector","YSF-Reflektor verbinden"},fields_ysflink,4},
 {"/api/ysf-unlink",{"Desconectar YSF","Disconnect YSF","YSF trennen"},nullptr,0},
 {"/api/dstar-settings",{"Parametros D-Star","D-Star settings","D-Star-Einstellungen"},fields_dstar,5},
 {"/api/dstar-link",{"Conectar D-Star","Connect D-Star","D-Star verbinden"},fields_dstarlink,3},
 {"/api/dstar-unlink",{"Desconectar D-Star","Disconnect D-Star","D-Star trennen"},nullptr,0},
 {"/api/m17-settings",{"Parametros M17","M17 settings","M17-Einstellungen"},fields_m17,3},
 {"/api/m17-link",{"Conectar M17","Connect M17","M17 verbinden"},fields_m17link,4},
 {"/api/m17-unlink",{"Desconectar M17","Disconnect M17","M17 trennen"},nullptr,0},
 {"/api/p25-settings",{"Parametros P25","P25 settings","P25-Einstellungen"},fields_p25,5},
 {"/api/p25-link",{"Conectar P25","Connect P25","P25 verbinden"},fields_p25link,3},
 {"/api/p25-unlink",{"Desconectar P25","Disconnect P25","P25 trennen"},nullptr,0},
 {"/api/nxdn-settings",{"Parametros NXDN","NXDN settings","NXDN-Einstellungen"},fields_nxdn,5},
 {"/api/nxdn-link",{"Conectar NXDN","Connect NXDN","NXDN verbinden"},fields_nxdnlink,3},
 {"/api/nxdn-unlink",{"Desconectar NXDN","Disconnect NXDN","NXDN trennen"},nullptr,0},
 {"/api/ysf2dmr-tg",{"Grupo TG","Talkgroup","Sprechgruppe"},fields_ysf2dmr,1},
 {"/api/nxdn2dmr-tg",{"Grupo TG","Talkgroup","Sprechgruppe"},fields_nxdn2dmr,1},
 {"/api/dmr2ysf-tg",{"Grupo TG","Talkgroup","Sprechgruppe"},fields_dmr2ysf,1},
 {"/api/dmr2nxdn-tg",{"Grupo TG","Talkgroup","Sprechgruppe"},fields_dmr2nxdn,1},
 {"/api/dmr2nxdn-id",{"ID de NXDN","NXDN ID","NXDN-ID"},fields_nxdnid,1},
 {"/api/save-pocsag-settings",{"POCSAG / DAPNET","POCSAG / DAPNET","POCSAG / DAPNET"},fields_pocsag,9},
 {"/api/save-hampager-settings",{"HamPager","HamPager","HamPager"},fields_hampager,3},
 {"/api/save-network-settings",{"Red y DNS","Network and DNS","Netzwerk und DNS"},fields_network,4},
 {"/api/save-time-settings",{"Hora y NTP","Time and NTP","Zeit und NTP"},fields_time,6},
 {"/api/save-wifi-ap-settings",{"SoftAP","SoftAP","SoftAP"},fields_ap,4},
 {"/api/save-wg-service",{"Servicio VPN","VPN service","VPN-Dienst"},fields_wg,1},
 {"/api/save-wg-config",{"Tunel WireGuard","WireGuard tunnel","WireGuard-Tunnel"},fields_wgconfig,7},
 {"/api/save-espnow-sender",{"Servicio Mesh","Mesh service","Mesh-Dienst"},fields_mesh,2},
 {"/api/save-espnow-modes",{"Modos Mesh","Mesh modes","Mesh-Modi"},fields_meshmodes,3},
 {"/api/save-mqtt-service",{"Servicio MQTT","MQTT service","MQTT-Dienst"},fields_mqtt,1},
 {"/api/save-mqtt-broker",{"Broker MQTT","MQTT broker","MQTT-Broker"},fields_mqttbroker,2},
 {"/api/save-mqtt-auth",{"Credenciales MQTT","MQTT credentials","MQTT-Zugangsdaten"},fields_mqttauth,2},
 {"/api/save-mqtt-topics",{"Temas MQTT","MQTT topics","MQTT-Themen"},fields_mqtttopics,4},
 {"/api/save-mqtt-advanced",{"MQTT avanzado","Advanced MQTT","MQTT erweitert"},fields_mqttadvanced,2},
 {"/api/save-mqtt-token",{"Token MQTT","MQTT token","MQTT-Token"},fields_mqtttoken,1},
 {"/api/save-telegram-service",{"Servicio Telegram","Telegram service","Telegram-Dienst"},fields_telegram,1},
 {"/api/save-telegram-bot",{"Bot Telegram","Telegram bot","Telegram-Bot"},fields_telegrambot,2},
 {"/api/save-telegram-ric",{"Reenvio RIC","RIC forwarding","RIC-Weiterleitung"},fields_telegramric,3},
 {"/api/dmr-single",{"Un TG a la vez","One TG at a time","Eine TG gleichzeitig"},fields_single,1},
 {"/api/dmr-ta",{"Talker Alias","Talker Alias","Talker Alias"},fields_ta,1},
 {"/api/dmr-self",{"Solo ID propio","Self only","Nur eigene ID"},fields_self,1},
 {"/api/dmr-unlink",{"Desconectar DMR","Disconnect DMR","DMR trennen"},nullptr,0},
 {"/api/mode-toggle",{"Servicio POCSAG","POCSAG service","POCSAG-Dienst"},fields_pager,2},
 {"/api/mode-toggle",{"Servicio DAPNET","DAPNET service","DAPNET-Dienst"},fields_dapnet,2},
 {"/api/reboot",{"Reiniciar equipo","Restart hotspot","Hotspot neu starten"},nullptr,0},
 {"/api/fcs-link",{"Conectar FCS","Connect FCS","FCS verbinden"},fields_fcslink,1},
 {"/api/touch-refresh-all",{"Actualizar todas las listas","Refresh all lists","Alle Listen aktualisieren"},nullptr,0},
 {"/api/lists-pause",{"Pausa durante descargas","Pause during downloads","Pause beim Download"},fields_pause,1},
 {"/api/save-security-settings",{"Acceso web","Web access","Web-Zugang"},fields_security,4},
 {"/api/save-modem-settings",{"Modem: depuracion","Modem debug","Modem-Debug"},fields_modemdebug,7},
 {"/api/firmware-check",{"Buscar firmware","Check firmware","Firmware suchen"},nullptr,0},
 {"/api/fw-banner",{"Avisos de actualizacion","Update notices","Update-Hinweise"},fields_fwbanner,2},
 {"/api/restart-services",{"Reiniciar servicios","Restart services","Dienste neu starten"},nullptr,0},
 {"/api/snapshots/save",{"Guardar copia","Save backup","Sicherung speichern"},fields_snapshot,2},
 {"/api/snapshots/load",{"Restaurar copia","Restore backup","Sicherung laden"},fields_snapshot,2},
 {"/api/snapshots/delete",{"Eliminar copia","Delete backup","Sicherung loeschen"},fields_snapshot,2},
 {"/api/littlefs/mkdir",{"Crear carpeta","Create folder","Ordner erstellen"},fields_lfspath,1},
 {"/api/littlefs/delete",{"Eliminar archivo/carpeta","Delete file/folder","Datei/Ordner loeschen"},fields_lfspath,1},
 {"/api/littlefs/writeowner",{"Registrar propietario","Write owner","Eigentuemer speichern"},nullptr,0},
 {"/api/xlx-link",{"Conectar XLX","Connect XLX","XLX verbinden"},fields_xlx,2},
 {"/api/xlx-off",{"Salir de XLX","Leave XLX","XLX verlassen"},nullptr,0},
 {"/api/touch-dmr-tg",{"Seleccionar TG DMR","Select DMR TG","DMR-TG waehlen"},fields_dmrtg,1},
};
}
