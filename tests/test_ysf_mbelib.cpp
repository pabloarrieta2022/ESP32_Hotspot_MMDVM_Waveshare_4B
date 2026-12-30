// Optional independent decoder bench. mbelib is external: never linked into the firmware.
// Input is signed LE PCM 8 kHz, mono. Output levels are useful engineering data, not a MOS/intelligibility test.
#include "src/mmdvm/w4b_ysf_origin.h"
#include "src/display/w4b_vocoder.h"
#include "src/display/w4b_agc.h"
extern "C" {
#include <mbelib.h>
}
#include <vector>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cassert>
#include <algorithm>
static unsigned bits(uint32_t n,unsigned len,char*o){for(unsigned i=0;i<len;i++)o[i]=(n>>(len-1-i))&1;return len;}
static double avg(const std::vector<double>& v){double a=0;for(auto x:v)a+=x;return a/v.size();}
static double correlation(const std::vector<double>&x,const std::vector<double>&y,int lag){
 double sx=0,sy=0,sxx=0,syy=0,sxy=0;int n=0;
 for(int i=0;i<(int)x.size();i++){int j=i+lag;if(j<0||j>=(int)y.size())continue;
  double a=x[i],b=y[j];sx+=a;sy+=b;sxx+=a*a;syy+=b*b;sxy+=a*b;n++;}
 double den=std::sqrt(std::max(0.,(n*sxx-sx*sx)*(n*syy-sy*sy)));return den?(n*sxy-sx*sy)/den:0;
}
int main(int argc,char**argv){
 if(argc!=2){fprintf(stderr,"Usage: test_ysf_mbelib speech.s16le\n");return 2;}
 FILE*f=fopen(argv[1],"rb");if(!f)return 2;std::vector<int16_t> pcm;int16_t q[800];while(size_t n=fread(q,2,800,f))pcm.insert(pcm.end(),q,q+n);fclose(f);
 if(pcm.size()<8*800)return 2;
 for(unsigned c: {5u,3u})for(unsigned scale: {100u,50u,25u,0u}){
  const bool wide=c==3;auto*enc=W4BVocoder::create(c,true);assert(enc);W4BYsf::Origin tx;tx.begin("N0CALL",wide,false,0);
  // The AMBE encoder has a one-frame algorithmic look-ahead; prime it before the measurement.
  int16_t priming[160]{};uint8_t primeCode[16]{};for(unsigned n=0;n<3;n++)if(W4BVocoder::encode(enc,priming,primeCode))break;
  mbe_parms cur{},prev{},enh{};mbe_initMbeParms(&cur,&prev,&enh);
  W4BAgc::TxProcessor agc;std::vector<double> input,out;unsigned miss=0,nonzero=0,clips=0;
  for(size_t i=0;i+800<=pcm.size();i+=800){
   W4BTerminal::Enc e[5]{};
   for(unsigned j=0;j<5;j++){
    int16_t in[160];for(unsigned k=0;k<160;k++)in[k]=int16_t(int32_t(pcm[i+j*160+k])*int(scale?scale:100)/100);if(!scale)agc.apply(in,160,50,true,c);assert(W4BVocoder::encode(enc,in,e[j].b));input.push_back(W4BAgc::measure(in,160).rms);
   }
   uint8_t frame[120];assert(tx.voice(frame,e,5)==0);
   uint8_t vc[5][YSF_VCH_BYTES];if(!wide)ysfDnGetVoice(frame,vc);
   YsfFich fich;assert(ysfFichDecode(frame,fich));int at[5];if(wide)assert(ysfVoiceFrSlots(fich,at)==5);
   for(unsigned j=0;j<5;j++){
    char raw[88]{},errstr[128]{};short speech[160]{};int errs=0,errs2=0;
    if(wide){uint8_t b[11];assert(!p25ImbeRawDecode(frame+at[j],b));for(unsigned k=0;k<11;k++)bits(b[k],8,raw+8*k);
     mbe_processImbe4400Data(speech,&errs,&errs2,errstr,raw,&cur,&prev,&enh,3);
    }else{Ambe49 a{};assert(!ysfVchDecode(vc[j],a));bits(a.a,12,raw);bits(a.b,12,raw+12);bits(a.c,25,raw+24);
     mbe_processAmbe2450Data(speech,&errs,&errs2,errstr,raw,&cur,&prev,&enh,3);
    }
    auto l=W4BAgc::measure(speech,160);out.push_back(l.rms);if(l.rms>30)nonzero++;clips+=l.clipped;if(errs||errs2)miss++;
   }
  }
  double best=-1;int lag=0;for(int k=-8;k<=8;k++){double v=correlation(input,out,k);if(v>best){best=v;lag=k;}}
  printf("%s mbelib scale=%u (0=TX AGC): blocks=%zu nonzero=%u decoder-errors=%u input mean RMS=%.0f decoded mean RMS=%.0f clips=%u envelope corr=%.3f lag=%d (20ms blocks)\n",
    wide?"VW IMBE":"DN AMBE",scale,out.size(),nonzero,miss,avg(input),avg(out),clips,best,lag);
  // Real independent decoding must not produce an all-zero stream; envelope and levels are reported, not claimed as quality.
  assert(nonzero>=out.size()/4&&avg(out)>30&&miss==0);
  W4BVocoder::destroy(enc);
 }
 puts("PASS: local DN/VW speech-coded YSF payloads decoded using external mbelib (not an intelligibility or network test)");
}
