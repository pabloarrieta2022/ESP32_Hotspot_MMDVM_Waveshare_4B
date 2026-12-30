#include "src/mmdvm/w4b_ysf_origin.h"
#include "src/display/w4b_screen_scope.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <initializer_list>
using namespace W4BYsf;
using W4BTerminal::Enc;
static void checkFich(const uint8_t*fr,uint8_t fi,uint8_t fn,bool wide,uint8_t dg){
 YsfFich f;assert(ysfFichDecode(fr,f));assert(f.fi()==fi&&f.fn()==fn&&f.ft()==6&&f.cs()==2&&
 f.cm()==YSF_CM_GROUP1&&!f.voip()&&f.mr()==YSF_MR_DIRECT&&f.dgid()==dg&&f.dt()==(wide?YSF_DT_VOICE_FR:YSF_DT_VD2));assert(!memcmp(fr,YSF_SYNC,5));
}
int main(){
 uint8_t frame[120],ref[120],d[20],pkt[155];Origin tx;
 for(bool wide:{false,true}){
  tx.begin("LU1TEST",wide,false,23);
  for(bool end:{false,true}){
   tx.header(frame,end);checkFich(frame,end?YSF_FI_TERMINATOR:YSF_FI_HEADER,0,wide,23);
   assert(ysfCsdDecode(frame,0,d)&&!memcmp(d,"**********LU1TEST   ",20));
   assert(ysfCsdDecode(frame,1,d)&&!memcmp(d,"LU1TEST   LU1TEST   ",20));
   ysfBuildData(pkt,"LU1TEST","LU1TEST","ALL",frame,127,end);
   assert(!memcmp(pkt,"YSFD",4)&&!memcmp(pkt+24,"ALL       ",10)&&pkt[34]==(254|end)&&!memcmp(pkt+35,frame,120));
  }
  for(unsigned k=0;k<16;k++){
   Enc e[5]{};
   for(unsigned i=0;i<5;i++){
    if(wide){for(unsigned j=0;j<11;j++)e[i].b[j]=uint8_t(k*17+i*13+j);}
    else{Ambe49 a{uint16_t(100+k),uint16_t(300+i),uint32_t(100000+k*16+i)};dmrAmbeEncode(a,e[i].b);}
   }
   unsigned count=k==15?2:5;assert(tx.slots()==5&&tx.voice(frame,e,count)==0);checkFich(frame,YSF_FI_COMMS,k%7,wide,23);
   if(wide){YsfFich f;ysfFichDecode(frame,f);int at[5];assert(ysfVoiceFrSlots(f,at)==5);
    for(unsigned i=0;i<5;i++){uint8_t raw[11];assert(p25ImbeRawDecode(frame+at[i],raw)==0);assert(!memcmp(raw,i<count?e[i].b:P25_NULL_IMBE,11));}}
   else{
    assert(ysfVd2Decode(frame,d));if(k%7==0)assert(!memcmp(d,"**********",10));else if(k%7<=3)assert(!memcmp(d,"LU1TEST   ",10));
    uint8_t v[5][YSF_VCH_BYTES];ysfDnGetVoice(frame,v);
    for(unsigned i=0;i<5;i++){Ambe49 a{};assert(!ysfVchDecode(v[i],a));uint8_t bits[9];dmrAmbeEncode(a,bits);if(i<count)assert(!memcmp(bits,e[i].b,9));else{auto s=ambeSilence();assert(a.a==s.a&&a.b==s.b&&a.c==s.c);}}
   }
  }
 }
 tx.begin("LU1TEST",false,true,0);tx.header(frame,false);ysf2dmrBuildHeader(ref,false,"LU1TEST","ALL",false);assert(!memcmp(frame,ref,120));
 tx.begin("LU1TEST",true,true,0);tx.header(frame,false);ysfVwBuildHeader(ref,false,"LU1TEST");assert(!memcmp(frame,ref,120));
 ImbeToYsfVw old;old.start();
 for(unsigned k=0;k<4;k++){Enc e[5]{};unsigned n=tx.slots();assert(n==(k?5:2));for(unsigned i=0;i<n;i++){memcpy(e[i].b,P25_NULL_IMBE,11);old.fifo.push(e[i].b);}tx.voice(frame,e,n);assert(old.nextFrame(ref,false));assert(!memcmp(frame,ref,120));}
 Pace p;p.start(1000);assert(!p.due(1099)&&p.due(1100));p.sent(1105);assert(p.next==1200);p.sent(1240);assert(p.next==1340&&!p.due(1241));p.start(UINT32_MAX-49);assert(!p.due(49)&&p.due(50));
 using namespace W4BScreen;
 assert(release(requested(WORLD),requested(STATUS))==ATLAS);
 assert(!release(requested(STATUS),requested(STATUS)));
 assert(requested(CLOCK,false)==0&&requested(CLOCK,true)==ATLAS&&requested(WORLD,false,false)==0);
 assert(release(requested(WIFI_SCAN),requested(ADMIN_EDIT))==SCAN);
 assert(!needQueues(false,false,false,false,false,false,false)&&needQueues(false,true,false,false,false,false,false)&&needQueues(true,false,false,false,false,false,false));
 puts("PASS: local DIRECT DN/VW FICH, CSD, DCH, DG-ID, YSFD sequence/EOT, 5-slot IMBE and AMBE payloads, padding, exact legacy layouts, pacing and foreground resource scope");
}
