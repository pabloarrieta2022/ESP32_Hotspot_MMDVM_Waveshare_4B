#pragma once
#include <cstdint>
namespace W4BAudioGain {
inline unsigned index(unsigned v){return v>100?100:v;}
inline int amplitude(unsigned v){return 22000*index(v)/100;}
inline int codec(unsigned v){return v?100:0;} // linear PCM gain; DAC fixed at full scale
inline int16_t saturate(int x){return int16_t(x>32767?32767:x<-32768?-32768:x);}
}
