// Compare native AMBE's actual 49/72-bit packing to the existing radio/YSF bridge,
// and actual IMBE payloads through its YSF VW framing, not merely two self-similar encoders.
#include "src/display/w4b_vocoder.h"
#include "src/mmdvm/ysf2dmr_codec.h"
#include "src/mmdvm/ysfp25_codec.h"
#include "src/mmdvm/ysf_codec.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cmath>
extern "C" {
#include "src/display/vocoder/ambe/ambe.h"
}
int main(){
 for(unsigned k=0,seed=0xC01DCAFE;k<1000;k++){
  uint8_t raw[49],dmr[9],again[9],vc[YSF_VCH_BYTES];Ambe49 a{},b{};
  for(unsigned i=0;i<49;i++){seed=seed*1664525u+1013904223u;raw[i]=seed>>31;}
  ambe_encode_frame(raw,dmr);
  assert(dmrAmbeDecode(dmr,a));uint32_t a0=0,b0=0,c0=0;for(unsigned i=0;i<12;i++){a0=(a0<<1)|raw[i];b0=(b0<<1)|raw[12+i];}for(unsigned i=24;i<49;i++)c0=(c0<<1)|raw[i];assert(a.a==a0&&a.b==b0&&a.c==c0);ysfVchEncode(a,vc);assert(!ysfVchDecode(vc,b));dmrAmbeEncode(b,again);
  assert(!memcmp(dmr,again,9));
  uint8_t round[49];assert(!ambe_decode_frame(again,round));assert(!memcmp(raw,round,49));
 }
 using namespace W4BVocoder;
 auto* e=create(5,true);auto*d=create(5,false);assert(e&&d);
 unsigned n=0;
 for(unsigned k=0;k<30;k++){
  int16_t input[160],output[320];uint8_t packet[16],out[9],vch[YSF_VCH_BYTES];Ambe49 a{},b{};
  for(unsigned j=0;j<160;j++)input[j]=int16_t(5000*std::sin((k*160+j)*0.19)+2000*std::sin((k*160+j)*0.26));
  if(!encode(e,input,packet))continue;
  assert(dmrAmbeDecode(packet,a));ysfVchEncode(a,vch);assert(!ysfVchDecode(vch,b));dmrAmbeEncode(b,out);assert(!memcmp(packet,out,9));assert(decode(d,out,output)==160);n++;
 }
 assert(n>=28);destroy(e);destroy(d);
 puts("PASS: native AMBE vs DMR/YSF DN bit packing (1000 raw frames and native PCM encoded speech frames)");
 e=create(3,true);d=create(3,false);assert(e&&d);ImbeToYsfVw vw;vw.start();
 for(unsigned k=0;k<6;k++){
  uint8_t expected[5][11]{},frame[120];unsigned count=k?5:2;
  for(unsigned j=0;j<count;j++){int16_t input[160];uint8_t encoded[16]{};for(unsigned i=0;i<160;i++)input[i]=int16_t(5000*std::sin((i+160*j)*0.17));assert(encode(e,input,encoded));memcpy(expected[j],encoded,11);assert(vw.fifo.push(encoded));}
  assert(vw.nextFrame(frame,false));YsfFich fich;assert(ysfFichDecode(frame,fich));ImbeFifo fifo;assert(ysfVwGetImbe(frame,fich,fifo)==0&&fifo.count==int(count));
  for(unsigned j=0;j<count;j++){uint8_t encoded[11];int16_t output[320];assert(fifo.pop(encoded));assert(!memcmp(encoded,expected[j],11));assert(decode(d,encoded,output)==160);}
 }
 destroy(e);destroy(d);puts("PASS: native IMBE PCM -> YSF VW -> IMBE bit-exact and decode");

}
