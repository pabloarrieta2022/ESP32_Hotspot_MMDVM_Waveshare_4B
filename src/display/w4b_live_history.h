#pragma once
#include "src/system/w4b_live_stats.h"
namespace W4BLive {
constexpr unsigned HISTORY=60;
struct Point {uint32_t rxB,txB,rxP,txP,modemR,modemT,ramKiB;};
struct History {
 Point points[HISTORY]{}; unsigned next=0,count=0;
 Counters previous{};uint32_t at=0;bool started=false;
 Point last{};
 bool sample(Counters c,uint32_t t,uint32_t ram){
  if(!started){previous=c;at=t;started=true;last.ramKiB=ram;return false;}
  uint32_t elapsed=t-at;if(elapsed<1000)return false;
  last={perSecond(c.rxBytes,previous.rxBytes,elapsed),perSecond(c.txBytes,previous.txBytes,elapsed),
    perSecond(c.rxPackets,previous.rxPackets,elapsed),perSecond(c.txPackets,previous.txPackets,elapsed),
    perSecond(c.modemRx,previous.modemRx,elapsed),perSecond(c.modemTx,previous.modemTx,elapsed),ram};
  previous=c;at=t;points[next]=last;next=(next+1)%HISTORY;if(count<HISTORY)++count;return true;
 }
 const Point& get(unsigned i)const{return points[(next+HISTORY-count+i)%HISTORY];}
};
}
