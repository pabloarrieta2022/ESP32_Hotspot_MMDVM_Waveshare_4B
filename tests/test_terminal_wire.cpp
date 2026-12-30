#include "src/display/w4b_terminal_wire.h"
#include "src/display/w4b_audio_gain.h"
#include "src/mmdvm/ysfp25_codec.h"
#include "src/mmdvm/ysf2dmr_codec.h"
#include <cassert>
#include <cstring>
#include <cstdio>
int main(){
 using namespace W4BTerminal;
 uint8_t b[4];char s[9];assert(fromHex("0123aBcD",8,b,4));toHex(b,4,s);assert(!strcmp(s,"0123abcd"));assert(!fromHex("012x",4,b,4));assert(!fromHex("0",1,b,4));assert(!fromHex("0000000000",10,b,4));
 Ring<int,3> r;int v;for(int i=0;i<5;i++)r.push(i);assert(r.n==3&&r.pop(v)&&v==2&&r.pop(v)&&v==3&&r.pop(v)&&v==4&&!r.pop(v));
 assert(scalePcm(-32768,0)==0&&scalePcm(32767,100)==32767&&scalePcm(10000,35)==3500);
 for(unsigned i=1;i<=100;i++)assert(W4BAudioGain::amplitude(i)>W4BAudioGain::amplitude(i-1));assert(oldToPct(0)==14&&oldToPct(1)==50&&oldToPct(2)==100);
 assert(fresh(3,0xfffffffe,10));assert(!fresh(401,0,400));
 // Use actual framer, verify VW header/voice, FICH and terminator, 5x20ms plus initial partial.
 ImbeToYsfVw tx;tx.start();uint8_t frame[120];YsfFich f;
 ysfVwBuildHeader(frame,false,"LU0TEST");assert(ysfFichDecode(frame,f)&&f.fi()==YSF_FI_HEADER&&f.dt()==YSF_DT_VOICE_FR);
 for(int i=0;i<7;i++)assert(tx.fifo.push(P25_NULL_IMBE));
 assert(tx.nextFrame(frame,false)&&ysfFichDecode(frame,f)&&f.fi()==YSF_FI_COMMS);
 assert(tx.nextFrame(frame,false)&&ysfFichDecode(frame,f)&&f.fi()==YSF_FI_COMMS);
 ysfVwBuildHeader(frame,true,"LU0TEST");assert(ysfFichDecode(frame,f)&&f.fi()==YSF_FI_TERMINATOR);
 uint8_t vc[5][13];for(auto &x:vc)ysfVchSilence(x);
 ysf2dmrBuildHeader(frame,false,"LU0TEST","ALL",false);assert(ysfFichDecode(frame,f)&&f.dt()==YSF_DT_VD2);
 ysf2dmrBuildVoice(frame,1,"LU0TEST","ALL","",vc,false);assert(ysfFichDecode(frame,f)&&f.fi()==YSF_FI_COMMS);
 puts("PASS: terminal bounded PCM / hex / gain / queue / rollover / YSF VW and DN framing");
}
