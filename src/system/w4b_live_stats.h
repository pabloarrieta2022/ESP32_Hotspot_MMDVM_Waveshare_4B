#pragma once
#include <stdint.h>
#include <stddef.h>
namespace W4BLive {
// Counts application radio UDP payloads, not link speed or Wi-Fi overhead.
struct Counters {
 uint32_t rxPackets,txPackets,rxBytes,txBytes,txFailures;
 uint32_t modemRx,modemTx,statusReplies,naks,lost,queueDrops,underruns;
 uint32_t statusAt;uint8_t modemMode,modemModes,modemFlags,space;bool spaceValid;
};
Counters snapshot();
void netRx(unsigned bytes);
void netTx(unsigned bytes,bool ok);
void modemRx(uint8_t cmd,const uint8_t*frame,unsigned len,int spaceIndex);
void modemTx(uint8_t cmd,bool written);
void queueDrop();
void underrun();
template<class U> int parse(U&udp){int n=udp.parsePacket();if(n>0)netRx(unsigned(n));return n;}
template<class U> int send(U&udp,const uint8_t*data,size_t len,bool strict=false){
 size_t n=udp.write(data,len);int ok=udp.endPacket();netTx(unsigned(n),ok!=0&&n==len);return strict?(ok!=0&&n==len):ok;
}
inline uint32_t perSecond(uint32_t now,uint32_t prev,uint32_t elapsedMs){
 if(!elapsedMs)return 0;uint64_t rate=uint64_t(uint32_t(now-prev))*1000/elapsedMs;return rate>UINT32_MAX?UINT32_MAX:uint32_t(rate);
}
inline bool recentStatus(const Counters&c,uint32_t t){return c.statusReplies&&uint32_t(t-c.statusAt)<2500;}
}
