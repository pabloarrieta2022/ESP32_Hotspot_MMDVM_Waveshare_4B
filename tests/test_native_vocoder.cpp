#include "src/display/w4b_vocoder.h"
#include <cassert>
#include <cmath>
#include <initializer_list>
#include <cstdio>
#include <cstring>
#include <chrono>
extern "C" {
#include "src/display/vocoder/codec2/codec2.h"
}
int main(){
 using namespace W4BVocoder;
 for(unsigned c:{1u,3u,4u,5u}){
  State *enc=create(c,true),*dec=create(c,false);assert(enc&&dec);
  uint8_t frame[16]{};int16_t in[160],out[320];uint64_t energy=0;unsigned frames=0;long long maxEnc=0,maxDec=0;
  for(unsigned i=0;i<25;++i){
   for(unsigned j=0;j<160;++j)in[j]=int16_t(7500*std::sin((i*160+j)*0.14)+2000*std::sin((i*160+j)*0.27));
   auto t=std::chrono::steady_clock::now();bool ok=encode(enc,in,frame);auto u=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-t).count();if(u>maxEnc)maxEnc=u;
   if(!ok)continue;t=std::chrono::steady_clock::now();assert(decode(dec,frame,out)==160);u=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-t).count();if(u>maxDec)maxDec=u;
   for(int j=0;j<160;j++)energy+=uint64_t(std::abs(int(out[j])));frames++;
  }
  assert(frames>=24&&energy>10000);destroy(enc);destroy(dec);printf("PASS codec %u: %u frames, nonzero PCM, maximum host encode %lld us / decode %lld us\n",c,frames,maxEnc,maxDec);
 }
 // Codec2 1600 receives 40ms / two 20ms PCM blocks.
 auto* e=codec2_create(CODEC2_MODE_1600);assert(e);int16_t input[320]{},out[320];uint8_t code[8]{};codec2_encode(e,code,input);codec2_destroy(e);
 auto*d=create(2,false);assert(d&&decode(d,code,out)==320);destroy(d);
 puts("PASS Codec2 1600 RX (320 samples)");
 assert(!create(0,false)&&!create(2,true)&&!create(9,false));
}
