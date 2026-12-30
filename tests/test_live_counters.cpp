#include "src/system/w4b_live_stats.h"
#include <cassert>
#include <cstdio>
uint32_t testNow=2000;
struct Udp{int incoming=0,success=1;size_t accept=0;unsigned writes=0,ends=0;
 int parsePacket(){int n=incoming;incoming=0;return n;}
 size_t write(const uint8_t*,size_t n){writes++;return accept?accept:n;}
 int endPacket(){ends++;return success;}
};
int main(){
 using namespace W4BLive;Udp u;uint8_t packet[155]{};
 assert(parse(u)==0);u.incoming=155;assert(parse(u)==155);
 assert(send(u,packet,155)==1);u.success=0;assert(send(u,packet,155)==0);u.success=1;u.accept=10;assert(send(u,packet,155)==1);
 auto c=snapshot();assert(c.rxPackets==1&&c.rxBytes==155&&c.txPackets==1&&c.txBytes==155&&c.txFailures==2&&u.writes==3&&u.ends==3);
 assert(send(u,packet,155,true)==0); // strict YSF local accounting rejects partial write
 uint8_t status[10]={0xe0,10,1,0x06,3,0x05,0,0,17,23};
 modemRx(1,status,10,9);c=snapshot();assert(c.statusReplies==1&&c.modemModes==6&&c.modemMode==3&&c.modemFlags==5&&c.space==23&&c.spaceValid&&recentStatus(c,testNow));
 modemRx(0x7f,status,4,-1);modemRx(0x21,status,3,-1);modemTx(0x20,true);modemTx(0x20,false);queueDrop();underrun();c=snapshot();assert(c.modemRx==3&&c.modemTx==1&&c.naks==1&&c.lost==1&&c.queueDrops==1&&c.underruns==1);
 testNow=4501;assert(!recentStatus(c,testNow));modemRx(1,status,6,9);c=snapshot();assert(c.statusReplies==2&&!c.spaceValid&&recentStatus(c,testNow));puts("PASS: real UDP write/end/read accounting, UART status, NAK, LOST, buffer validity, failures, stale guard");
}
