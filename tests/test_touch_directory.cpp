#include "src/display/w4b_touch_directory.h"
#include "src/system/system_ysfdir.h"
#include "src/system/system_fcsdir.h"
#include "src/system/system_dstardir.h"
#include "src/system/system_m17dir.h"
#include "src/system/system_p25nxdndir.h"
#include "src/system/system_dmrhostdir.h"
#include "src/display/w4b_ui_settings.h"
#include "src/system/w4b_ota.h"
#include <LittleFS.h>
#include "src/system/system_xlxdir.h"
#include "src/system/system_tgdir.h"
#include <cassert>
#include <cstdio>
#include <cstring>
LittleFSClass LittleFS;
static YsfReflector rows[12];static YsfDirData ys{};static bool favorite=false,refresh=false;
void ysfDirRequest(){} void ysfDirRefresh(){refresh=true;} YsfDirState ysfDirState(){return YSD_READY;} const YsfDirData*ysfDirData(){return &ys;}
bool ysfIsFavorite(uint32_t id){return id==3&&favorite;} bool ysfToggleFavorite(uint32_t id){if(id==3)favorite=!favorite;return favorite;}
bool fcsIsFavorite(uint32_t){return false;} bool fcsToggleFavorite(uint32_t){return false;}
void fcsDirRequest(){} void fcsDirRefresh(){} FcsDirState fcsDirState(){return FSD_EMPTY;} const FcsDirData*fcsDirData(){return nullptr;}
void dstarDirRequest(){} void dstarDirRefresh(){} DStarDirState dstarDirState(){return DSD_EMPTY;} const DStarDirData*dstarDirData(){return nullptr;}
void m17DirRequest(){} void m17DirRefresh(){} M17DirState m17DirState(){return M7D_EMPTY;} const M17DirData*m17DirData(){return nullptr;}
void refDirRequest(RefDirKind){} void refDirRefresh(RefDirKind){} RefDirState refDirState(RefDirKind){return RFD_EMPTY;} const RefDirData*refDirData(RefDirKind){return nullptr;}
void dmrHostDirRequest(){} void dmrHostDirRefresh(){} bool dmrHostDirLoaded(){return true;} bool dmrHostDirRunning(){return false;}const BMServer*dmrServerList(int&n){n=0;return nullptr;}
void xlxDirRequest(){} void xlxDirRefresh(){} XlxDirState xlxDirState(){return XLD_EMPTY;} const XlxDirData*xlxDirData(){return nullptr;}
void tgDirRequest(){} void tgDirRefresh(){} TgDirState tgDirState(){return TGD_EMPTY;} const TgDirData*tgDirData(){return nullptr;}
namespace W4BUI {bool radioBusy(){return false;}}
namespace W4BOta {int state(){return Idle;}}
int main(){
 using namespace W4BDirectory;
 ys.count=12;ys.entries=rows;
 for(int i=0;i<12;i++){rows[i].id=i+1;snprintf(rows[i].name,sizeof rows[i].name,"AR-Demo%d",i+1);strcpy(rows[i].host,"example.test");rows[i].port=42000;}
 Results r;
 assert(request(YSF,"ar-demo",1));assert(!request(YSF,"",0));service();assert(result(r));assert(r.total==12&&r.count==5&&!strcmp(r.rows[0].id,"00006"));
 assert(request(YSF,"00003",0));service();assert(result(r)&&r.total==1&&r.rows[0].port==42000);
 assert(request(YSF,"00003",0,Favorite,3));service();assert(result(r)&&r.rows[0].favorite);
 assert(request(YSF,"nonexistent",0));service();assert(result(r)&&r.count==0);
 assert(request(YSF,"",0,Refresh));service();assert(result(r)&&refresh&&r.status==1);
 puts("PASS: real directory adapter pagination, case-insensitive search, ID, favorite, empty and refresh");
}
