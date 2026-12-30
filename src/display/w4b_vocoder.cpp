#include "w4b_vocoder.h"
#include <cstdlib>
#include <cstring>
#include <new>
#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#endif
extern "C" {
#include "vocoder/ambe/ambe.h"
#include "vocoder/ambe/ambe_fx.h"
#include "vocoder/rf/mbe/imbe.h"
#include "vocoder/rf/mbe/mbe_est.h"
#include "vocoder/codec2/codec2.h"
}
namespace W4BVocoder {
struct ImbeState {
 imbe_dec_state_t ds; mbe_params_t p; mbe_state_t ms; mbe_frame_t prev,cur;
 int32_t buf[MBE_BUF_WORDS]; imbe_state_t es; mbe_est_state_t est;
 imbe_mem_t dec(){return {&ds,&p,{&ms,&prev,&cur,buf}};}
 imbe_enc_mem_t enc(){return {&es,&est,&p,buf};}
};
struct State {
 unsigned codec; bool tx; struct CODEC2* c2;
 union {ambe_decoder ad; ambe_encoder ae; ImbeState im;};
};
// All allocations are owned by the single audio worker. Host round-trip tests use sequential calls on two states.
static unsigned scratchRefs=0,encoderRefs=0;static void* encoderWorkspace=nullptr;
static void* allocatePS(size_t size){
#ifdef ESP_PLATFORM
 return heap_caps_calloc(1,size,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
 return calloc(1,size);
#endif
}
unsigned bytes(unsigned c){return c==1||c==2?8:c==3?11:c==4||c==5?9:0;}
State* create(unsigned c,bool tx){
 if(!bytes(c)||(tx&&c==2))return nullptr;
#ifdef ESP_PLATFORM
 void* p=heap_caps_calloc(1,sizeof(State),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
 void* p=calloc(1,sizeof(State));
#endif
 if(!p)return nullptr;
 auto*s=new(p) State{};s->codec=c;s->tx=tx;
 if(c==4||c==5){
  if(!scratchRefs){ambe_scratch=(int32_t*)allocatePS(AMBE_SCRATCH_WORDS*sizeof(int32_t));if(!ambe_scratch){free(s);return nullptr;}}
  scratchRefs++;
  if(tx){
   if(!encoderRefs){encoderWorkspace=allocatePS(ambe_enc_workspace_size());if(!encoderWorkspace){if(--scratchRefs==0){free(ambe_scratch);ambe_scratch=nullptr;}free(s);return nullptr;}ambe_enc_workspace_bind(encoderWorkspace);}
   encoderRefs++;
  }
 }
 if(c==1||c==2){s->c2=codec2_create(c==1?CODEC2_MODE_3200:CODEC2_MODE_1600);if(!s->c2){free(s);return nullptr;}}
 else if(c==3){if(tx){auto m=s->im.enc();imbe_enc_init(&m);}else{auto m=s->im.dec();imbe_dec_init(&m);}}
 else if(tx){if(c==4)ambe_enc_init_dstar(&s->ae);else ambe_enc_init(&s->ae);}
 else ambe_dec_init(&s->ad);
 return s;
}
void destroy(State*s){if(s){
 if(s->c2)codec2_destroy(s->c2);
 if(s->codec==4||s->codec==5){
  if(s->tx&&encoderRefs&&!--encoderRefs){ambe_enc_workspace_bind(nullptr);free(encoderWorkspace);encoderWorkspace=nullptr;}
  if(scratchRefs&&!--scratchRefs){free(ambe_scratch);ambe_scratch=nullptr;}
 }
 s->~State();free(s);
}}
unsigned decode(State*s,const uint8_t* frame,int16_t out[320]){
 if(!s||s->tx)return 0;
 switch(s->codec){
 case 1:case 2:codec2_decode(s->c2,out,frame);return s->codec==1?160:320;
 case 3:{auto m=s->im.dec();imbe_dec_frame(&m,frame,0,out);break;}
 case 4:ambe_dec_frame_dstar(&s->ad,frame,out);break;
 case 5:ambe_dec_frame(&s->ad,frame,out);break;
 default:return 0;
 }return 160;
}
bool encode(State*s,const int16_t in[160],uint8_t out[16]){
 if(!s||!s->tx)return false;
 switch(s->codec){
 case 1:codec2_encode(s->c2,out,const_cast<int16_t*>(in));return true;
 case 3:{auto m=s->im.enc();imbe_enc_frame(&m,in,out);return true;}
 case 4:case 5:return ambe_enc_frame(&s->ae,in,out)==1;
 default:return false;
 }
}
}
