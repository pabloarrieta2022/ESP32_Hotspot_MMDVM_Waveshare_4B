#include "src/display/w4b_agc.h"
#include "src/display/w4b_live_history.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cmath>
using namespace W4BAgc;
int main(){
 Processor agc;int16_t frame[160];auto tone=[&](int a){for(int i=0;i<160;++i)frame[i]=int16_t(a*std::sin(i*0.314159265));};
 tone(32000);auto loud=agc.apply(frame,160,100,true);assert(loud.gainQ8<256&&loud.output.peak<=ceiling&&loud.output.rms<=6500);
 for(int i=0;i<120;++i){tone(3500);auto r=agc.apply(frame,160,100,true);assert(r.output.peak<=ceiling);}
 tone(3500);auto soft=agc.apply(frame,160,100,true);assert(soft.gainQ8>256&&soft.output.rms>5000&&soft.output.rms<6500);
 tone(32000);auto next=agc.apply(frame,160,100,true);assert(next.gainQ8<256&&next.output.peak<=ceiling);
 for(auto&i:frame)i=-32768;auto manual=agc.apply(frame,160,100,false);assert(manual.input.clipped==160&&manual.limited&&manual.output.peak<=ceiling);
 tone(32000);auto mute=agc.apply(frame,160,0,true);assert(mute.output.peak==0&&mute.input.peak>0);
 for(int i=0;i<40;i++){tone(0);auto s=agc.apply(frame,160,100,true);assert(s.output.peak==0);}
 tone(0);auto s=agc.apply(frame,160,100,true);assert(s.gainQ8==256);
 using namespace W4BLive;History h;Counters c{};assert(!h.sample(c,1000,22));c.rxBytes=2500;c.txBytes=500;c.rxPackets=5;c.modemTx=18;assert(h.sample(c,2000,21));assert(h.last.rxB==2500&&h.last.txB==500&&h.last.rxP==5&&h.last.modemT==18);
 c.rxBytes+=1500;assert(!h.sample(c,2500,21));assert(h.sample(c,3500,20));assert(h.last.rxB==1000);
 for(unsigned i=0;i<70;i++){c.rxBytes+=100;assert(h.sample(c,4500+i*1000,20));}assert(h.count==60&&h.get(59).rxB==100);
 assert(perSecond(50,UINT32_MAX-49,1000)==100);
 assert(!recentStatus(c,4000));c.statusReplies=1;c.statusAt=3500;assert(recentStatus(c,4000)&&!recentStatus(c,6500));
 printf("PASS: AGC quiet/loud attenuation and recovery, limiter, clipping and mute; actual byte/packet/frame deltas, rollover, history and stale status\n");
}
