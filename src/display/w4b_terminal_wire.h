#pragma once
#include <stdint.h>
#include <stddef.h>
namespace W4BTerminal {
constexpr unsigned SAMPLES=160, PCM_BYTES=SAMPLES*2, MAX_BATCH=4;
constexpr unsigned TX_IMBE=1, TX_AMBE=2, TX_C2=4;
constexpr unsigned HOLD_MS=400, LEASE_MS=1600, MAX_TX_MS=60000;
inline int nibble(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;}
inline bool fromHex(const char*s,size_t n,uint8_t*out,size_t cap){
 if(n%2||n/2>cap)return false;
 for(size_t i=0;i<n/2;i++){int a=nibble(s[2*i]),b=nibble(s[2*i+1]);if(a<0||b<0)return false;out[i]=uint8_t(a*16+b);}return true;
}
inline void toHex(const uint8_t*p,size_t n,char*out){const char h[]="0123456789abcdef";for(size_t i=0;i<n;i++){out[i*2]=h[p[i]>>4];out[i*2+1]=h[p[i]&15];}out[n*2]=0;}
template<class T,unsigned N> struct Ring {
 T v[N];unsigned h=0,n=0;
 void clear(){h=n=0;}
 void push(const T&t){if(n==N){h=(h+1)%N;--n;}v[(h+n)%N]=t;++n;}
 bool pop(T&t){if(!n)return false;t=v[h];h=(h+1)%N;--n;return true;}
};
struct Pcm {int16_t s[SAMPLES];};
struct Enc {uint8_t b[16];};
inline unsigned frameSize(unsigned c){return c==3?11:c==5?9:c==1?8:0;}
inline bool fresh(uint32_t now,uint32_t then,uint32_t ttl){return uint32_t(now-then)<ttl;}
inline uint8_t clampPercent(unsigned v){return v>100?100:v;}
inline int16_t scalePcm(int16_t x,unsigned p){return int16_t(int32_t(x)*clampPercent(p)/100);}
inline uint8_t oldToPct(unsigned v){return v==0?14:v==2?100:50;}
inline uint8_t pctToOld(unsigned v){return v<33?0:v<75?1:2;}
}
