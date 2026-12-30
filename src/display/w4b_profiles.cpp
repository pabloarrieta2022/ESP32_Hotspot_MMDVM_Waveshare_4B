#include "src/display/w4b_profiles.h"
#include "src/display/w4b_ui_settings.h"
#include "src/system/w4b_ota.h"
#include "src/system/system_logger.h"
#include "src/mmdvm/mmdvm_mode.h"
#include "src/mmdvm/mmdvm_ysf.h"
#include "src/mmdvm/mmdvm_dstar.h"
#include "src/mmdvm/mmdvm_m17.h"
#include "src/mmdvm/mmdvm_p25.h"
#include "src/mmdvm/mmdvm_nxdn.h"
#include <Preferences.h>
#include <atomic>
extern String userCallsign,dmrServer,dmrPassword;
extern uint32_t userDmrId,dmrRxFreq,dmrTxFreq;
extern uint16_t dmrPort;
extern uint8_t dmrColorCode,dmrRfPower,userDmrSsid;
extern bool dmrServerEspNow;
namespace W4BUI {
namespace {
constexpr uint32_t MAGIC=0x50363031;
struct Profile { uint32_t magic; char name[25],call[17],server[96],password[65]; uint32_t id,rx,tx;uint16_t port;uint8_t mode,cc,power,ssid; bool espnow;YsfSettings ysf; DStarSettings ds; M17Settings m17; TgSettings p25,nxdn; };
struct CrossProfile {uint32_t magic=0x58383030, xTg=0,nTg=0,dTg=9,dnTg=9;uint16_t nRadio=0,dnId=0;};
struct ProfileV2 {Profile base;CrossProfile cross;};
std::atomic<uint32_t> rebootAt{0};
bool valid(Profile &p){return p.magic==MAGIC&&p.name[0]&&p.name[24]==0&&p.call[16]==0&&p.server[95]==0&&p.password[64]==0&&p.cc<=15&&p.port&&p.mode<MMDVM_MODE_COUNT;}
bool load(uint8_t i,Profile&p,CrossProfile* cross=nullptr){if(i>=PROFILE_COUNT)return false;Preferences n;if(!n.begin("mmdvm",true))return false;char k[12];snprintf(k,sizeof(k),"w4b_prof%u",i);bool ok=false;size_t len=n.getBytesLength(k);
 if(len==sizeof(p)){ok=n.getBytes(k,&p,sizeof(p))==sizeof(p)&&valid(p);if(cross)cross->magic=0;}
 else if(len==sizeof(ProfileV2)){ProfileV2 v{};ok=n.getBytes(k,&v,sizeof(v))==sizeof(v)&&valid(v.base)&&v.cross.magic==0x58383030;if(ok){p=v.base;if(cross)*cross=v.cross;}}
 n.end();return ok;}
}
bool profileLabel(uint8_t i,char*n,size_t cap,uint8_t*m){Profile p{};bool ok=load(i,p);if(ok){strlcpy(n,p.name,cap);if(m)*m=p.mode;}else if(cap)snprintf(n,cap,"Perfil %u (vacio)",i+1);return ok;}
bool captureProfile(uint8_t i,const char*n){if(i>=PROFILE_COUNT||radioBusy()||W4BOta::state()!=W4BOta::Idle||!n||!*n||strlen(n)>24||userCallsign.length()>16||dmrServer.length()>95||dmrPassword.length()>64)return false;
 Profile p{};p.magic=MAGIC;strlcpy(p.name,n,sizeof(p.name));strlcpy(p.call,userCallsign.c_str(),sizeof(p.call));strlcpy(p.server,dmrServer.c_str(),sizeof(p.server));strlcpy(p.password,dmrPassword.c_str(),sizeof(p.password));p.id=userDmrId;p.rx=dmrRxFreq;p.tx=dmrTxFreq;p.port=dmrPort;p.mode=mmdvmActiveMode;p.cc=dmrColorCode;p.power=dmrRfPower;p.ssid=userDmrSsid;p.espnow=dmrServerEspNow;p.ysf=ysfSettings;p.ds=dstarSettings;p.m17=m17Settings;p.p25=p25Link.s;p.nxdn=nxdnLink.s;
 ProfileV2 pv{};pv.base=p;Preferences x;if(x.begin("xmode",true)){pv.cross.xTg=x.getULong("x_tg",0);pv.cross.nTg=x.getULong("n_tg",0);pv.cross.dTg=x.getULong("d_tg",9);pv.cross.dnTg=x.getULong("dn_tg",9);pv.cross.nRadio=x.getUShort("n_rtg",0);pv.cross.dnId=x.getUShort("dn_id",0);x.end();}
 Preferences v;if(!v.begin("mmdvm",false))return false;char k[12];snprintf(k,sizeof(k),"w4b_prof%u",i);bool ok=mmdvmCrossMode(p.mode)?v.putBytes(k,&pv,sizeof(pv))==sizeof(pv):v.putBytes(k,&p,sizeof(p))==sizeof(p);v.end();return ok;
}
bool queueProfile(uint8_t i){Profile p{};if(radioBusy()||W4BOta::state()!=W4BOta::Idle||!load(i,p))return false;Preferences v;if(!v.begin("mmdvm",false))return false;bool ok=v.putUChar("w4b_pending",i)==1;v.end();if(ok)rebootAt.store(millis()+1800);return ok;}
bool applyBootProfile(){Preferences v;if(!v.begin("mmdvm",false))return false;uint8_t i=v.getUChar("w4b_pending",255);if(i==255){v.end();return false;}v.remove("w4b_pending");v.end();Profile p{};CrossProfile cp{};if(!load(i,p,&cp))return false;
 userCallsign=p.call;userDmrId=p.id;userDmrSsid=p.ssid;dmrServer=p.server;dmrPassword=p.password;dmrPort=p.port;dmrRxFreq=p.rx;dmrTxFreq=p.tx;dmrColorCode=p.cc;dmrRfPower=p.power;dmrServerEspNow=p.espnow;
 ysfSettings=p.ysf;ysfSaveSettings();dstarSettings=p.ds;dstarSaveSettings();m17Settings=p.m17;m17SaveSettings();p25Link.s=p.p25;p25Link.save();nxdnLink.s=p.nxdn;nxdnLink.save();
 if(cp.magic==0x58383030){Preferences x;if(x.begin("xmode",false)){x.putULong("x_tg",cp.xTg);x.putULong("n_tg",cp.nTg);x.putULong("d_tg",cp.dTg);x.putULong("dn_tg",cp.dnTg);x.putUShort("n_rtg",cp.nRadio);x.putUShort("dn_id",cp.dnId);x.end();}}
 Preferences m;if(m.begin("mmode",false)){m.putUChar("active",p.mode);m.end();}
 addLogMessage("[W4B] Perfil aplicado al arranque (Wi-Fi/hardware intactos)");return true;
}
void tickProfileRestart(){uint32_t at=rebootAt.load();if(at&&(int32_t)(millis()-at)>=0&&!radioBusy()&&W4BOta::state()==W4BOta::Idle&&digitalRead(0)!=LOW){rebootAt.store(0);ESP.restart();}}
}
