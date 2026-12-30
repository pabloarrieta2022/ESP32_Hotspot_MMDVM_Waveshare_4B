#pragma once
// Local YSF endpoint, NOT a crossmode / RF frame generator.
// Original implementation using this project's existing FICH, FEC and voice primitives.
// Protocol field comparison: DroidStar ysf.cpp and MMDVMHost YSFControl.cpp.
// No radio hardware identifier or vendor ID is invented for the direct profile.
#include "src/mmdvm/ysf2dmr_codec.h"
#include "src/mmdvm/ysfp25_codec.h"
#include "src/display/w4b_terminal_wire.h"
namespace W4BYsf {
struct Origin {
 char source[11]{};
 bool wide=false, legacy=false;
 uint8_t dgid=0,fn=0;
 uint32_t voiceFrames=0;
 void begin(const char*call,bool vw,bool old,uint8_t group);
 void header(uint8_t out[120],bool end) const;
 unsigned slots() const {return wide&&legacy&&!voiceFrames?2:5;}
 // Returns number of invalid coded voice blocks replaced with silence.
 unsigned voice(uint8_t out[120],const W4BTerminal::Enc* speech,unsigned count);
};
struct Pace {
 uint32_t next=0;
 void start(uint32_t t){next=t+100;}
 bool due(uint32_t t)const{return int32_t(t-next)>=0;}
 uint32_t late(uint32_t t)const{return due(t)?t-next:0;}
 // Preserve the 100 ms phase for small scheduling jitter, never catch up in bursts.
 void sent(uint32_t t){next=late(t)>20?t+100:next+100;}
};
}
