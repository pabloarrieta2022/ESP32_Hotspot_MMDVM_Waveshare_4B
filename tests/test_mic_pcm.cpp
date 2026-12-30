#include "src/display/w4b_mic_pcm.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace W4BMic;
int main(){
 W4BTerminal::Pcm out{};
 int16_t stereo[640];Convert cv;
 for(unsigned i=0;i<320;i++){stereo[2*i]=int16_t(i%2?1000:-1000);stereo[2*i+1]=int16_t(i%2?2000:-2000);}
 auto raw=measureRaw(stereo);assert(raw.leftRms==1000&&raw.rightRms==2000&&raw.leftPeak==1000&&raw.rightPeak==2000&&raw.channel==0&&!raw.clips);
 stereo[0]=-32768;stereo[1]=32767;raw=measureRaw(stereo);assert(raw.leftPeak==32768&&raw.rightPeak==32767&&raw.clips==2);
 puts("PASS: PCM16 raw measurement: independent ADCs, true RMS/peak and clip count");
 for(unsigned frame=0;frame<15;frame++){
  for(unsigned i=0;i<320;i++){int s=6000*sin(2*3.141592653589793*500*(i+320*frame)/16000);stereo[2*i]=s+1200;stereo[2*i+1]=-s+900;}
  auto l=cv.process(stereo,out);assert(!l.flat&&!l.overload&&l.channel==1);
  // Anti-phase microphones must not cancel, and 8 kHz PCM must carry the tone.
  assert(W4BAgc::measure(out.s,160).rms>3000);
 }
 memset(stereo,0,sizeof stereo);assert(cv.process(stereo,out).flat);
 for(unsigned i=0;i<640;i++)stereo[i]=(i&2)?32767:-32768;assert(cv.process(stereo,out).overload);
 Convert second;
 for(unsigned frame=0;frame<12;frame++){for(unsigned i=0;i<320;i++){stereo[2*i]=0;stereo[2*i+1]=4000*sin(2*3.141592653589793*700*(i+320*frame)/16000);}auto l=second.process(stereo,out);assert(l.channel==2&&!l.flat);assert(W4BAgc::measure(out.s,160).rms>1900);}
 Convert force;for(unsigned i=0;i<320;i++){stereo[2*i]=0;stereo[2*i+1]=4000*sin(2*3.141592653589793*700*i/16000);}
 auto forced=force.process(stereo,out,1);assert(forced.channel==1&&forced.flat);
 forced=force.process(stereo,out,2);assert(forced.channel==2&&!forced.flat&&W4BAgc::measure(out.s,160).rms>1000);
 W4BAgc::TxProcessor agc;
 for(unsigned f=0;f<40;f++){for(unsigned i=0;i<160;i++)out.s[i]=i%2?900:-900;auto r=agc.apply(out.s,160,50,true);if(f==39)assert(r.output.rms>1800);}
 for(auto& v:out.s)v=30000;auto r=agc.apply(out.s,160,100,true);assert(r.output.peak<=24000);
 for(auto& v:out.s)v=1234;r=agc.apply(out.s,160,0,true);assert(!r.output.peak);
 for(auto& v:out.s)v=5000;r=agc.apply(out.s,160,50,false);assert(r.output.rms==5000);
 for(auto& v:out.s)v=16000;r=agc.apply(out.s,160,50,true,5);assert(r.output.peak<=4500);
 for(auto& v:out.s)v=16000;r=agc.apply(out.s,160,50,false,5);assert(r.output.rms==16000);
 puts("PASS: forced ADC1/ADC2 diagnostics and independent TX AGC, peak limiter, hard mute, manual gain");
 puts("PASS: ES7210 stereo->mono decimation, DC blocker, opposite phase, active ADC selection, flat/clipped guards");
}
