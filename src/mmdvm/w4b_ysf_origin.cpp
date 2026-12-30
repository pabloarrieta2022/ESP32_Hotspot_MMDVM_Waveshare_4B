#include "src/mmdvm/w4b_ysf_origin.h"
#include <string.h>
namespace W4BYsf {
static void directFich(uint8_t*out,bool wide,uint8_t fi,uint8_t fn,uint8_t group){
 YsfFich f;f.b[0]=2u<<4;f.setFi(fi);f.setCm(YSF_CM_GROUP1);
 f.setFn(fn);f.setFt(6);f.setDt(wide?YSF_DT_VOICE_FR:YSF_DT_VD2);
 f.setMr(YSF_MR_DIRECT);f.setVoip(false);f.setDgid(group);
 ysfAddSync(out);ysfFichEncode(f,out);
}
static void setGroup(uint8_t*out,uint8_t g){
 if(!g)return;
 YsfFich f;if(ysfFichDecode(out,f)){f.setDgid(g);ysfFichEncode(f,out);}
}
void Origin::begin(const char*call,bool vw,bool old,uint8_t group){
 memset(source,0,sizeof source);if(call)strncpy(source,call,10);
 wide=vw;legacy=old;dgid=group<=99?group:0;fn=0;voiceFrames=0;
}
void Origin::header(uint8_t out[120],bool end) const {
 if(legacy){
  if(wide)ysfVwBuildHeader(out,end,source);
  else ysf2dmrBuildHeader(out,end,source,"ALL",false);
  setGroup(out,dgid);return;
 }
 memset(out,0,120);directFich(out,wide,end?YSF_FI_TERMINATOR:YSF_FI_HEADER,0,dgid);
 uint8_t d[20];memset(d,'*',10);ysfPadCallsign(source,reinterpret_cast<char*>(d+10));ysfCsdEncode(out,0,d);
 memcpy(d,d+10,10);ysfCsdEncode(out,1,d);
}
unsigned Origin::voice(uint8_t out[120],const W4BTerminal::Enc* speech,unsigned count){
 const unsigned n=slots();unsigned bad=0;
 if(wide){
  if(legacy){
   // Exact old layout: initial 2 IMBE slots + DCH, then full voice.
   memset(out,0,120);YsfFich f;f.b[0]=2<<4;f.setFi(YSF_FI_COMMS);f.setCm(1);
   f.setFn(voiceFrames==1?1:0);f.setFt(voiceFrames<=1?1:0);f.setDt(YSF_DT_VOICE_FR);f.setDgid(dgid);
   ysfAddSync(out);ysfFichEncode(f,out);
   if(!voiceFrames){uint8_t d[20];memset(d,' ',20);memcpy(d+15,YSF_VW_RADIO_ID,5);ysfVwDchEncode(out,d);}
   int at[5];ysfVoiceFrSlots(f,at);
   for(unsigned i=0;i<n;i++)p25ImbeRawEncode(i<count?speech[i].b:P25_NULL_IMBE,out+at[i]);
  }else{
   memset(out,0,120);directFich(out,true,YSF_FI_COMMS,fn,dgid);
   for(unsigned i=0;i<n;i++)p25ImbeRawEncode(i<count?speech[i].b:P25_NULL_IMBE,out+YSF_PAYLOAD_OFFSET+18*i);
  }
 }else{
  uint8_t vch[5][YSF_VCH_BYTES];
  for(unsigned i=0;i<5;i++){
   Ambe49 a{};if(i>=count)a=ambeSilence();else if(!dmrAmbeDecode(speech[i].b,a)){a=ambeSilence();++bad;}
   ysfVchEncode(a,vch[i]);
  }
  if(legacy){ysf2dmrBuildVoice(out,fn,source,"ALL","",vch,false);setGroup(out,dgid);}
  else{
   memset(out,0,120);directFich(out,false,YSF_FI_COMMS,fn,dgid);
   uint8_t d[10];memset(d,' ',10);
   if(fn==0)memset(d,'*',10);
   else if(fn<=3)ysfPadCallsign(source,reinterpret_cast<char*>(d));
   // Optional metadata left blank; do not impersonate a physical transceiver.
   else if(fn==6)memset(d,0,10);
   ysfVd2Encode(out,d);ysfDnPutVoice(out,vch);
  }
 }
 fn=(fn+1)%7;++voiceFrames;return bad;
}
}
