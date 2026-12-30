#include "src/display/w4b_touch_directory.h"
#include "src/system/system_ysfdir.h"
#include "src/system/system_fcsdir.h"
#include "src/system/system_dstardir.h"
#include "src/system/system_m17dir.h"
#include "src/system/system_p25nxdndir.h"
#include "src/system/system_dmrhostdir.h"
#include "src/mmdvm/mmdvm_ysf.h"
#include "src/display/w4b_ui_settings.h"
#include "src/system/w4b_ota.h"
#include <atomic>
#include <LittleFS.h>
#include "src/system/system_xlxdir.h"
#include "src/system/system_tgdir.h"
#include <cstring>
#include <cctype>
#include <cstdio>
namespace W4BDirectory {
namespace {
std::atomic<uint8_t> phase{0}; // 0 idle, 1 queued, 2 completed
Kind kind; Command command; uint32_t fav; unsigned pg;
char filter[65]; Results data;
bool contains(const char* s,const char* q){
 if(!q[0])return true;
 for(;*s;s++){unsigned i=0;while(q[i]&&s[i]&&tolower((unsigned char)s[i])==tolower((unsigned char)q[i]))++i;if(!q[i])return true;}
 return false;
}
void add(const char* id,const char* name,const char* host,uint16_t port,bool favorite=false){
 if(kind!=FILES&&!contains(id,filter)&&!contains(name,filter)&&!contains(host,filter))return;
 unsigned n=data.total++;
 if(n/5!=pg||data.count>=5)return;
 auto&r=data.rows[data.count++];snprintf(r.id,sizeof r.id,"%s",id);snprintf(r.name,sizeof r.name,"%s",name);snprintf(r.host,sizeof r.host,"%s",host);r.port=port;r.favorite=favorite;
}
}
bool request(Kind k,const char*q,unsigned page,Command cmd,uint32_t f){
 if(phase.load()==1)return false;
 kind=k;command=cmd;pg=page;fav=f;snprintf(filter,sizeof filter,"%s",q);phase.store(1);return true;
}
bool pending(){return phase.load()==1;}
bool result(Results &out){if(phase.load()!=2)return false;out=data;phase.store(0);return true;}
void service(){
 if(phase.load()!=1)return;
 data={};data.page=pg;char id[16];
 if(command==Favorite&&(!W4BUI::radioBusy()&&W4BOta::state()==W4BOta::Idle)){
  if(kind==YSF&&fav)ysfToggleFavorite(fav);
  if(kind==FCS&&fav)fcsToggleFavorite(fav);
 }
 switch(kind){
 case YSF:{if(command==Refresh)ysfDirRefresh();else if(ysfDirState()==YSD_EMPTY)ysfDirRequest();data.status=ysfDirState();auto*d=ysfDirData();if(d)for(int i=0;i<d->count;i++){auto&r=d->entries[i];snprintf(id,sizeof id,"%05lu",(unsigned long)r.id);add(id,r.name,r.host,r.port,ysfIsFavorite(r.id));}break;}
 case FCS:{if(command==Refresh)fcsDirRefresh();else if(fcsDirState()==FSD_EMPTY)fcsDirRequest();data.status=fcsDirState();auto*d=fcsDirData();if(d)for(int i=0;i<d->count;i++){auto&r=d->rooms[i];snprintf(id,sizeof id,"%05lu",(unsigned long)r.id);add(id,r.name,"",0,fcsIsFavorite(r.id));}break;}
 case DSTAR:{if(command==Refresh)dstarDirRefresh();else if(dstarDirState()==DSD_EMPTY)dstarDirRequest();data.status=dstarDirState();auto*d=dstarDirData();if(d)for(int i=0;i<d->count;i++){auto&r=d->entries[i];add(r.name,r.name,r.host,0);}break;}
 case M17:{if(command==Refresh)m17DirRefresh();else if(m17DirState()==M7D_EMPTY)m17DirRequest();data.status=m17DirState();auto*d=m17DirData();if(d)for(int i=0;i<d->count;i++){auto&r=d->entries[i];add(r.name,r.name,r.host,r.port);}break;}
 case P25:case NXDN:{auto k=kind==P25?RFD_P25:RFD_NXDN;if(command==Refresh)refDirRefresh(k);else if(refDirState(k)==RFD_EMPTY)refDirRequest(k);data.status=refDirState(k);auto*d=refDirData(k);if(d)for(int i=0;i<d->count;i++){auto&r=d->entries[i];snprintf(id,sizeof id,"%lu",(unsigned long)r.id);add(id,r.host,r.host,r.port);}break;}
 case BACKUP:case FILES:{
  const char* path=kind==BACKUP?"/config":(filter[0]?filter:"/");
  if(path[0]!='/'||strstr(path,"..")){data.status=3;break;}
  File dir=LittleFS.open(path);if(!dir||!dir.isDirectory()){data.status=3;break;}
  data.status=2;
  for(File f=dir.openNextFile();f;f=dir.openNextFile()){
   const char* name=f.name();const char* slash=strrchr(name,'/');if(slash)name=slash+1;
   char full[96];int len=snprintf(full,sizeof full,"%s%s%s",path,strcmp(path,"/")?"/":"",name);
   if(len>0&&len<int(sizeof full)){
    if(kind==FILES)add("",name,full,f.isDirectory()?1:0);
    else{size_t n=strlen(name);if(n>4&&n<=36&&!strcmp(name+n-4,".txt")&&!f.isDirectory()){char key[40];snprintf(key,sizeof key,"%.*s",int(n-4),name);add(key,key,full,0);}}
   }
   f.close();
  }
  dir.close();break;
 }
 case XLX:{if(command==Refresh)xlxDirRefresh();else if(xlxDirState()==XLD_EMPTY)xlxDirRequest();data.status=xlxDirState();auto*d=xlxDirData();if(d)for(int i=0;i<d->count;i++){auto&r=d->entries[i];add(r.num,r.country[0]?r.country:r.num,r.host,uint16_t(r.module));}break;}
 case TG:{if(command==Refresh)tgDirRefresh();else if(tgDirState()==TGD_EMPTY)tgDirRequest();data.status=tgDirState();auto*d=tgDirData();if(d)for(int i=0;i<d->count;i++){auto&r=d->entries[i];snprintf(id,sizeof id,"%lu",(unsigned long)r.tg);add(id,r.name,"",0);}break;}
 case DMR:{if(command==Refresh)dmrHostDirRefresh();else if(!dmrHostDirLoaded()&&!dmrHostDirRunning())dmrHostDirRequest();data.status=dmrHostDirRunning()?1:2;int n=0;auto*d=dmrServerList(n);if(d)for(int i=0;i<n;i++){auto&r=d[i];add("",r.name,r.address,r.port);}break;}
 }
 if(command==Refresh&&kind!=FILES&&kind!=BACKUP)data.status=1;
 phase.store(2);
}
}
