#pragma once
#include <stdint.h>
#include <stddef.h>
namespace W4BAgc {
// 20 ms voice frame, 8 kHz. Levels are PCM magnitudes (0..32768), NOT RF strength.
struct Level{uint16_t rms=0,peak=0,clipped=0;};
inline uint32_t root(uint32_t x){uint32_t b=1u<<30,r=0;while(b>x)b>>=2;while(b){if(x>=r+b){x-=r+b;r=(r>>1)+b;}else r>>=1;b>>=2;}return r;}
inline Level measure(const int16_t*s,unsigned n){
 Level l{};if(!n)return l;uint64_t sum=0;
 for(unsigned i=0;i<n;i++){int32_t v=s[i];unsigned a=unsigned(v<0?-v:v);if(a>l.peak)l.peak=a;if(a>=32760)++l.clipped;sum+=uint32_t(a*a);}
 l.rms=root(uint32_t(sum/n));return l;
}
struct Result{Level input,output;uint16_t gainQ8=256;bool limited=false;};
constexpr unsigned targetRms=6000,ceiling=18000,minGain=32,maxGain=768;
class Processor{
 uint32_t g=256;unsigned silence=0;
public:
 void reset(){g=256;silence=0;}
 Result apply(int16_t*s,unsigned n,unsigned vol,bool agc){
  Result r{};r.input=measure(s,n);vol=vol>100?100:vol;
  if(!agc){g=256;silence=0;}
  else if(r.input.rms>=150){
   silence=0;unsigned desired=targetRms*256u/r.input.rms;
   if(desired<minGain)desired=minGain;if(desired>maxGain)desired=maxGain;
   // immediate attenuation, ~0.5 s upward time constant, no gain pumping in noise.
   if(desired<g)g=desired;else g+=(desired-g+23)/24;
  }else if(++silence>=25){g=256;silence=25;}
  unsigned applied=g; // peak limiter independent from AGC and volume.
  if(r.input.peak&&uint32_t(r.input.peak)*applied>ceiling*256u){
   applied=ceiling*256u/r.input.peak;r.limited=true;if(agc&&applied<g)g=applied;
  }
  r.gainQ8=applied;
  for(unsigned i=0;i<n;i++){int32_t v=int32_t(s[i])*int32_t(applied)/256;v=v*int32_t(vol)/100;s[i]=int16_t(v);}
  r.output=measure(s,n);return r;
 }
};
// TX gain is independent of speaker AGC: gate upward gain below speech threshold,
// clamp peaks immediately, ramp upwards slowly, and respect hard mute (gain 0).
class TxProcessor {
 uint32_t automatic=256;
public:
 void reset(){automatic=256;}
 Result apply(int16_t*s,unsigned n,unsigned gain,bool enabled,unsigned codec=0){
  Result r{};r.input=measure(s,n);if(gain>100)gain=100;
  const unsigned manual=gain*256/50;
  // External mbelib speech bench found AMBE+2 output much hotter than IMBE.
  // Use a conservative headroom profile for AMBE+2 only when TX AGC is enabled.
  // Disabling TX AGC preserves conventional proportional manual gain for A/B tests.
  const bool narrow=enabled&&codec==5;
  const unsigned target=narrow?1000u:4800u,peakLimit=narrow?4500u:24000u;
  if(!enabled||!manual)automatic=256;
  else if(r.input.rms>=180){
   unsigned base=uint32_t(r.input.rms)*manual/256;
   unsigned desired=base?target*256/base:1024;
   if(desired<64)desired=64;if(desired>768)desired=768;
   if(desired<automatic)automatic=desired;else automatic+=(desired-automatic+15)/16;
  }else if(automatic>256)automatic-=(automatic-256+7)/8;
  unsigned applied=manual*automatic/256;if(applied>1024)applied=1024;
  if(r.input.peak&&uint32_t(r.input.peak)*applied>peakLimit*256u){
   applied=peakLimit*256u/r.input.peak;r.limited=true;
  }
  r.gainQ8=applied;
  for(unsigned i=0;i<n;i++)s[i]=int16_t(int32_t(s[i])*int32_t(applied)/256);
  r.output=measure(s,n);return r;
 }
};
}
