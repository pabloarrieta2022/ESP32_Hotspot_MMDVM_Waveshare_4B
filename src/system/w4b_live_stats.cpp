#include "src/system/w4b_live_stats.h"
#include <Arduino.h>
#include <atomic>
namespace W4BLive {
namespace{
std::atomic<uint32_t> rp{0},tp{0},rb{0},tb{0},tf{0},mr{0},mt{0},sr{0},nk{0},lost{0},qd{0},ur{0},at{0},state{0};
std::atomic<bool> spaceOk{false};
}
void netRx(unsigned n){rp++;rb.fetch_add(n);}
void netTx(unsigned n,bool ok){if(ok){tp++;tb.fetch_add(n);}else tf++;}
void modemRx(uint8_t cmd,const uint8_t*f,unsigned len,int idx){
 mr++;
 if(cmd==0x7f)nk++;
 // MMDVM LOST indications (DSTAR, DMR TS1/TS2, YSF, P25, NXDN, M17).
 if(cmd==0x12||cmd==0x19||cmd==0x1b||cmd==0x21||cmd==0x32||cmd==0x41||cmd==0x48)lost++;
 if(cmd==1&&len>=6){
  bool valid=idx>=0&&unsigned(idx)<len;
  state=uint32_t(f[4])|(uint32_t(f[3])<<8)|(uint32_t(f[5])<<16)|(uint32_t(valid?f[idx]:0)<<24);
  spaceOk=valid;at=millis();sr++;
 }
}
void modemTx(uint8_t,bool ok){if(ok)mt++;}
void queueDrop(){qd++;}
void underrun(){ur++;}
Counters snapshot(){
 uint32_t st=state.load();return {rp.load(),tp.load(),rb.load(),tb.load(),tf.load(),mr.load(),mt.load(),sr.load(),nk.load(),lost.load(),qd.load(),ur.load(),at.load(),uint8_t(st),uint8_t(st>>8),uint8_t(st>>16),uint8_t(st>>24),spaceOk.load()};
}
}
