// Waveshare 4B ES7210: two 16-bit microphones at 16 kHz -> mono 8 kHz PCM.
// Host-testable; no heap, no floating point, no mixing channels that can cancel each other.
#pragma once
#include "src/display/w4b_terminal_wire.h"
#include "src/display/w4b_agc.h"
namespace W4BMic {
struct Levels {uint16_t leftRms,rightRms,leftPeak,rightPeak,clips;uint8_t channel;bool flat,overload;};
// Diagnostic-only: measure unfiltered stereo input for PCM16 loopback.
inline Levels measureRaw(const int16_t*src){
 uint64_t energy[2]{};uint16_t peak[2]{},clips=0;
 for(unsigned i=0;i<320;i++)for(unsigned c=0;c<2;c++){
  int32_t v=src[2*i+c];unsigned a=unsigned(v<0?-v:v);
  energy[c]+=uint64_t(a)*a;if(a>peak[c])peak[c]=a;if(a>=32760)++clips;
 }
 return {uint16_t(W4BAgc::root(uint32_t(energy[0]/320))),uint16_t(W4BAgc::root(uint32_t(energy[1]/320))),
  peak[0],peak[1],clips,0,false,false};
}
class Convert {
 int32_t prev[2]{},dc[2]{};
 uint32_t avg[2]{};
 bool initialized=false;uint8_t selected=0;unsigned frames=0;
 static int16_t sat(int32_t x){return int16_t(x>32767?32767:x< -32768?-32768:x);}
 static unsigned mag(int32_t x){return unsigned(x<0?-x:x);}
public:
 // Input: 320 stereo sample pairs, ordered L,R; output: 160 samples (20 ms).
 Levels process(const int16_t *src,W4BTerminal::Pcm&out,unsigned forced=0){
  uint64_t energy[2]{};uint16_t peak[2]{},clip[2]{};int16_t min[2]={32767,32767},max[2]={-32768,-32768};
  // Use a persistent high-pass filter on each input, then choose a single microphone.
  int16_t data[2][W4BTerminal::SAMPLES];
  if(!initialized){prev[0]=src[0];prev[1]=src[1];initialized=true;}
  for(unsigned i=0;i<W4BTerminal::SAMPLES;i++)for(unsigned c=0;c<2;c++){
   int16_t a=src[4*i+c],b=src[4*i+c+2];
   if(a<min[c])min[c]=a;if(b<min[c])min[c]=b;if(a>max[c])max[c]=a;if(b>max[c])max[c]=b;
   if(mag(a)>=32760)clip[c]++;if(mag(b)>=32760)clip[c]++;
   int32_t v=(int32_t(a)+b)/2; // 16 kHz -> 8 kHz, basic anti-alias averaging
   // DC blocker, pole ~0.96 at 8 kHz, approximately 52 Hz.
   int32_t y=v-prev[c]+(dc[c]*246)/256;prev[c]=v;dc[c]=y;
   const int16_t z=sat(y);data[c][i]=z;unsigned m=mag(z);energy[c]+=uint64_t(m)*m;if(m>peak[c])peak[c]=m;
  }
  uint16_t rms[2]={uint16_t(W4BAgc::root(uint32_t(energy[0]/W4BTerminal::SAMPLES))),uint16_t(W4BAgc::root(uint32_t(energy[1]/W4BTerminal::SAMPLES)))};
  for(unsigned c=0;c<2;c++){if(!frames)avg[c]=rms[c];else avg[c]=(avg[c]*7+rms[c])/8;}
  unsigned other=1-selected;
  bool bad[2]={int32_t(max[0])-min[0]<=2||clip[0]>=240,int32_t(max[1])-min[1]<=2||clip[1]>=240};
  if((bad[selected]&&!bad[other])||(!bad[other]&&avg[other]>avg[selected]+150&&avg[other]*2>avg[selected]*3&&frames%10==0))selected=other;
  if(forced==1||forced==2)selected=forced-1;
  ++frames;for(unsigned i=0;i<W4BTerminal::SAMPLES;i++)out.s[i]=data[selected][i];
  return {rms[0],rms[1],peak[0],peak[1],clip[selected],uint8_t(selected+1),
   forced?int32_t(max[selected])-min[selected]<=2:int32_t(max[0])-min[0]<=2&&int32_t(max[1])-min[1]<=2,
   forced?clip[selected]>=240:bad[0]&&bad[1]&&!(int32_t(max[0])-min[0]<=2&&int32_t(max[1])-min[1]<=2)};
 }
};
}
