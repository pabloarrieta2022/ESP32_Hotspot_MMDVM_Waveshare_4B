#pragma once
// W4B touch frequency entry. Integer Hz only at the radio/shared web boundary.
#include <cstdint>
#include <cstdio>
namespace W4BRfEntry {
constexpr uint32_t MIN_HZ=10000000u, MAX_HZ=2000000000u;
constexpr uint32_t STEPS_HZ[]={1000,5000,6250,12500,25000,100000,1000000};
constexpr unsigned STEP_COUNT=sizeof(STEPS_HZ)/sizeof(STEPS_HZ[0]);
inline bool parseMHz(const char *s,uint32_t &hz){
 if(!s||!*s)return false;
 uint64_t whole=0,fraction=0;unsigned digits=0,fd=0;bool dot=false;
 for(;*s;++s){
  if(*s=='.'||*s==','){if(dot||!digits)return false;dot=true;continue;}
  if(*s<'0'||*s>'9')return false;
  if(dot){if(++fd>6)return false;fraction=fraction*10+unsigned(*s-'0');}
  else {if(++digits>4)return false;whole=whole*10+unsigned(*s-'0');}
 }
 if(dot&&!fd)return false;
 while(fd<6){fraction*=10;++fd;}
 uint64_t n=whole*1000000u+fraction;
 if(n<MIN_HZ||n>MAX_HZ)return false;
 hz=uint32_t(n);return true;
}
inline void formatMHz(uint32_t hz,char *b,size_t n){
 snprintf(b,n,"%lu.%06lu",(unsigned long)(hz/1000000u),(unsigned long)(hz%1000000u));
}
inline bool adjust(uint32_t &hz,unsigned step,bool up){
 if(step>=STEP_COUNT||hz<MIN_HZ||hz>MAX_HZ)return false;
 int64_t v=int64_t(hz)+(up?int64_t(STEPS_HZ[step]):-int64_t(STEPS_HZ[step]));
 if(v<MIN_HZ||v>MAX_HZ)return false;
 hz=uint32_t(v);return true;
}
}
