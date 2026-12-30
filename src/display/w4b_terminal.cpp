#include "src/display/w4b_terminal.h"
#if defined(BOARD_WAVESHARE_4B)
#include "src/display/w4b_vocoder.h"
#include "src/display/w4b_screen_scope.h"
#include "src/display/w4b_ui_settings.h"
#include "src/system/w4b_ota.h"
#include "src/mmdvm/mmdvm_mode.h"
#include "src/mmdvm/mmdvm_ysf.h"
#include "src/mmdvm/mmdvm_dmr.h"
#include "src/mmdvm/mmdvm_m17.h"
#include "src/mmdvm/mmdvm_p25.h"
#include "src/mmdvm/mmdvm_nxdn.h"
#include "src/mmdvm/mmdvm_dmr2nxdn.h"
#include "src/mmdvm/mmdvm_dstar.h"
#include <Preferences.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <atomic>
#include <cstring>
#include <new>
#ifdef ESP_PLATFORM
#include <esp_attr.h>
#include "src/system/w4b_health.h"
#include "src/system/system_logger.h"
#endif
namespace W4BTerminal {
namespace {
struct Coded {uint8_t codec; Enc data; uint32_t at;};
struct Buffers {Ring<Coded,48> in;Ring<Enc,35> enc;};
Buffers*b=nullptr;std::atomic<bool> allocated{false};
portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
std::atomic<bool> testing{false};
std::atomic<uint16_t> interopBits{1024}; // bit10 TX AGC, bits 8..9 mic, bit7 legacy, bits0..6 DG-ID
std::atomic<uint32_t> tailSid{0},tailAt{0};
std::atomic<uint8_t> tailCodec{0};
constexpr uint32_t TAIL_MS=900;
W4BAgc::TxProcessor txAgc; // worker-only state
std::atomic<uint8_t> flags{0},codec{0},pressedMode{0},gain{50},ysfWide{0},err{0};
std::atomic<uint32_t> sid{0},pressedTarget{0},touch{0},pressedAt{0},lastVoice{0},nPlay{0},nMic{0},drop{0},costUs{0};
std::atomic<bool> hw{false},micOk{false},air{false},useAgc{true},focus{false},prepared{false};
std::atomic<uint8_t> stage{0};
std::atomic<uint32_t> txHeap{0},txLargest{0},txStack{0};
#ifdef ESP_PLATFORM
// Retained breadcrumb only (no flash writes during audio or a panic).
struct TxBreadcrumb{uint32_t magic,step,heap,largest,stack;};
RTC_NOINIT_ATTR TxBreadcrumb txCrumb;
constexpr uint32_t TX_MAGIC=0x57344254u;
#endif
std::atomic<uint32_t> meterAt{0},meterIn{0},meterOut{0},meterState{0},clipTotal{0};
bool physical=false; // display task only
// Only audio worker owns this state; closeAudioWorker is called once worker exited.
W4BVocoder::State* engine=nullptr;
unsigned engineCodec=0;bool engineTx=false,primed=false,second=false;
uint32_t engineSession=0,decodedAt=0;int16_t* pcm=nullptr; // only RX worker, allocated explicitly in PSRAM
bool flag(unsigned bit){return (flags.load()&bit)!=0;}
bool safe(){return flag(1)&&W4BOta::state()==W4BOta::Idle&&!mmdvmModeSwitching();}
unsigned selectedCodec(){
 if(mmdvmActiveMode==MMDVM_MODE_YSF&&ysfLinked())return ysfWide.load()?3:5;
 if(mmdvmActiveMode==MMDVM_MODE_DMR&&dmrTerminalTarget())return 5;
 if(mmdvmActiveMode==MMDVM_MODE_NXDN&&nxdnLink.linked()&&!nxdnLink.pendingChange()&&dmr2nxdnNxdnIdConfigured())return 5;
 if(mmdvmActiveMode==MMDVM_MODE_P25&&p25Link.linked()&&!p25Link.pendingChange())return 3;
 if(mmdvmActiveMode==MMDVM_MODE_DSTAR&&dstarLinked())return 4;
 if(mmdvmActiveMode==MMDVM_MODE_M17&&m17Linked())return 1;
 return 0;
}
uint32_t selectedTarget(){
 switch(mmdvmActiveMode){case MMDVM_MODE_DMR:return dmrTerminalTarget();case MMDVM_MODE_NXDN:return nxdnLink.s.reflId;case MMDVM_MODE_P25:return p25Link.s.reflId;default:return 0;}
}
bool allocate(){
 if(allocated.load())return true;
 if(!W4BUI::resources(17000,9000,sizeof(Buffers)+131072)){err=1;return false;}
 void*p=heap_caps_calloc(1,sizeof(Buffers),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(!p){err=1;return false;}
 portENTER_CRITICAL(&mux);if(!b){b=new(p) Buffers{};p=nullptr;allocated=true;}portEXIT_CRITICAL(&mux);if(p)free(p);
 if(err.load()<5)err=0;return true;
}
void clearQueues(){portENTER_CRITICAL(&mux);if(b){b->in.clear();b->enc.clear();}portEXIT_CRITICAL(&mux);lastVoice=0;}
void dropBuffers(){portENTER_CRITICAL(&mux);auto*p=b;b=nullptr;allocated=false;portEXIT_CRITICAL(&mux);if(p)free(p);}
bool ensureEngine(unsigned c,bool tx,uint32_t session){
 if(engine&&engineCodec==c&&engineTx==tx&&engineSession==session)return true;
 W4BVocoder::destroy(engine);engine=nullptr;second=false;
 if(!W4BUI::resources(9000,2500,131072)){err=1;return false;}
 engine=W4BVocoder::create(c,tx);engineCodec=c;engineTx=tx;engineSession=session;
 if(!engine){err=2;return false;}
 if(!tx&&!pcm){pcm=(int16_t*)heap_caps_malloc(320*sizeof(int16_t),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(!pcm){W4BVocoder::destroy(engine);engine=nullptr;err=1;return false;}}if(tx||err.load()<5)err=0;return true;
}
void elapsed(uint32_t start){uint32_t dt=micros()-start;costUs=dt;}
}
void begin(){Preferences p;if(p.begin("mmdvm",true)){flags=p.getUChar("w4b_term14",p.getUChar("w4b_term",0)&3)&7;gain=clampPercent(p.getUChar("w4b_micgain",50));ysfWide=p.getUChar("w4b_ysfvw",0)?1:0;useAgc=p.getUChar("w4b_agc15",1)!=0;interopBits=p.getUShort("w4b_interop17",1024);p.end();}
#ifdef ESP_PLATFORM
 auto reason=esp_reset_reason();if(txCrumb.magic==TX_MAGIC&&txCrumb.step&&
 (reason==ESP_RST_PANIC||reason==ESP_RST_TASK_WDT||reason==ESP_RST_INT_WDT||reason==ESP_RST_WDT||reason==ESP_RST_BROWNOUT)){
  flags.fetch_and(uint8_t(~4));{Preferences q;if(q.begin("mmdvm",false)){q.putUChar("w4b_term14",flags.load());q.end();}}err=8;txHeap=txCrumb.heap;txLargest=txCrumb.largest;txStack=txCrumb.stack;
  char line[150];snprintf(line,sizeof line,"[W4B PTT] Reset durante TX: fase %lu, RAM %lu, bloque %lu, pila %lu. PTT desarmado.",(unsigned long)txCrumb.step,(unsigned long)txCrumb.heap,(unsigned long)txCrumb.largest,(unsigned long)txCrumb.stack);addLogMessage(line);
 }
 txCrumb.magic=0;
#endif
}
bool configure(bool enabled,bool monitor,bool allow){
 if(enabled&&(W4BOta::state()!=W4BOta::Idle||W4BUI::radioBusy()))return false;
 uint8_t f=(enabled?1:0)|(monitor?2:0)|(allow?4:0);if(f==flags.load())return true;
 Preferences p;if(!p.begin("mmdvm",false))return false;bool ok=p.putUChar("w4b_term14",f)==1;p.end();
 if(ok){flags=f;if(!enabled||!allow||!monitor)cancel();}return ok;
}
bool audioOptions(unsigned g,bool wide){
 if(g>100||W4BUI::radioBusy()||W4BOta::state()!=W4BOta::Idle)return false;
 Preferences p;if(!p.begin("mmdvm",false))return false;
 bool ok=p.putUChar("w4b_micgain",g)==1&&p.putUChar("w4b_ysfvw",wide)==1;p.end();
 if(ok){gain=g;ysfWide=wide;}return ok;
}
Interop interop(){auto v=interopBits.load();return {bool(v&128),bool(v&1024),uint8_t((v&127)<=99?v&127:0),uint8_t(((v>>8)&3)<=2?(v>>8)&3:0)};}
bool setInterop(Interop v){
 if(v.dgid>99||v.mic>2||sid.load()||tailSid.load()||air.load()||W4BUI::radioBusy()||W4BOta::state()!=W4BOta::Idle||testing.load())return false;
 uint16_t bits=v.dgid|(v.legacy?128:0)|(uint16_t(v.mic)<<8)|(v.txAgc?1024:0);
 if(bits==interopBits.load())return true;
 Preferences p;if(!p.begin("mmdvm",false))return false;
 bool ok=p.putUShort("w4b_interop17",bits)==2;p.end();if(ok)interopBits=bits;return ok;
}
bool agcEnabled(){return useAgc.load();}
bool setAgc(bool on){
 if(W4BOta::state()!=W4BOta::Idle||sid.load()||tailSid.load())return false;
 if(on==useAgc.load())return true;
 Preferences p;if(!p.begin("mmdvm",false))return false;
 bool ok=p.putUChar("w4b_agc15",on?1:0)==1;p.end();if(ok)useAgc=on;return ok;
}
void reportMeter(const W4BAgc::Result&r,bool tx){
 meterIn=uint32_t(r.input.rms)|(uint32_t(r.input.peak)<<16);
 meterOut=uint32_t(r.output.rms)|(uint32_t(r.output.peak)<<16);
 meterState=uint32_t(r.gainQ8)|(uint32_t(tx)<<16)|(uint32_t(r.limited)<<17);
 if(r.input.clipped)clipTotal.fetch_add(r.input.clipped);
 auto t=millis();meterAt=t?t:1;
}
void clearMeter(){meterAt=0;}
Meter meter(){
 uint32_t at=meterAt.load(),a=meterIn.load(),b=meterOut.load(),s=meterState.load();
 bool valid=at&&uint32_t(millis()-at)<400&&flag(1);
 return {valid,valid&&bool(s&(1u<<16)),valid&&bool(s&(1u<<17)),uint16_t(valid?a:0),uint16_t(valid?a>>16:0),uint16_t(valid?b:0),uint16_t(valid?b>>16:0),uint16_t(valid?s:256),clipTotal.load()};
}
bool disableRuntime(){return configure(false,false,false);}
void setFocus(bool active){focus=active;}
bool txFocus(){return focus.load()&&flag(1)&&(flag(4)||testing.load());}
void setLocalTest(bool active){testing=active;if(active)cancel();}
bool localTest(){return testing.load();}
const char* errorText(uint8_t e){switch(e){case 1:return "PSRAM/cola insuficiente";case 2:return "Vocoder no disponible";case 3:return "RAM interna/DMA insuficiente";case 4:return "I2S/codec no inicializado";case 5:return "PTT: memoria insuficiente";case 6:return "PTT: margen de pila bajo";case 7:return "PTT: preparacion interrumpida";case 8:return "PTT desarmado tras reinicio";case 9:return "PTT: encoder demasiado lento";case 10:return "MIC: ADC sin senal valida";case 11:return "MIC: ADC saturado";default:return "OK";}}
void txCheckpoint(uint8_t step,uint32_t f,uint32_t l,uint32_t st){
 stage=step;if(f)txHeap=f;if(l)txLargest=l;if(st)txStack=st;
#ifdef ESP_PLATFORM
 if(W4BOta::state()==W4BOta::Idle)W4BHealth::checkpoint(step?W4BHealth::PTT:W4BHealth::IDLE,step);
 if(step){txCrumb.heap=txHeap.load();txCrumb.largest=txLargest.load();txCrumb.stack=txStack.load();txCrumb.step=step;txCrumb.magic=TX_MAGIC;}else txCrumb.magic=0;
#endif
}
void cancel(){portENTER_CRITICAL(&mux);sid=0;codec=0;prepared=false;tailSid=0;if(b){b->in.clear();b->enc.clear();}portEXIT_CRITICAL(&mux);lastVoice=0;}
bool draining(){return tailSid.load()!=0;}
bool drainPermitted(unsigned c,uint32_t session){
 return session&&tailSid.load()==session&&tailCodec.load()==c&&safe()&&flag(4)&&
  mmdvmActiveMode==MMDVM_MODE_YSF&&selectedCodec()==c&&fresh(millis(),tailAt.load(),TAIL_MS)&&!testing.load();
}
unsigned drainCount(unsigned c,uint32_t session){
 if(!drainPermitted(c,session))return 0;
 portENTER_CRITICAL(&mux);unsigned n=b&&tailSid.load()==session?b->enc.n:0;portEXIT_CRITICAL(&mux);return n;
}
bool drainEncoded(unsigned c,uint32_t session,Enc&e){
 if(!drainPermitted(c,session))return false;
 portENTER_CRITICAL(&mux);bool ok=b&&tailSid.load()==session&&b->enc.pop(e);portEXIT_CRITICAL(&mux);return ok;
}
void finishDrain(uint32_t session){
 portENTER_CRITICAL(&mux);if(session&&tailSid.load()==session){tailSid=0;if(b)b->enc.clear();}portEXIT_CRITICAL(&mux);
}
void press(bool down){
 uint32_t now=millis();
 if(!down){
  const auto c=codec.load();const auto session=sid.load();
  // Only a normal, fresh physical release of an already on-air YSF call may drain.
  if(physical&&air.load()&&mmdvmActiveMode==MMDVM_MODE_YSF&&session&&txPermitted(c)){
   portENTER_CRITICAL(&mux);
   if(sid.load()==session&&b){tailCodec=c;tailAt=now;tailSid=session;sid=0;codec=0;prepared=false;}
   portEXIT_CRITICAL(&mux);
  }else if(physical||session)cancel();
  physical=false;return;
 }
 touch=now;if(physical)return;physical=true;
 if(testing.load()||!safe()||!flag(4)||!allocated.load()||draining()||W4BUI::radioBusy()||!selectedCodec())return;
 if(stage.load()&&(hw.load()||air.load())){err=7;return;}
 unsigned c=selectedCodec();if(c==1&&m17WebTalking())return;
 clearQueues();prepared=false;err=0;txHeap=txLargest=txStack=0;txCheckpoint(1);codec=c;pressedMode=mmdvmActiveMode;pressedTarget=selectedTarget();pressedAt=now;uint32_t s=esp_random();sid=s?s:1;
}
bool txPermitted(unsigned c){
 return !testing.load()&&safe()&&flag(4)&&allocated.load()&&sid.load()&&codec.load()==c&&pressedMode.load()==mmdvmActiveMode&&pressedTarget.load()==selectedTarget()&&selectedCodec()==c&&fresh(millis(),touch.load(),HOLD_MS)&&fresh(millis(),pressedAt.load(),rfTotSeconds&&uint32_t(rfTotSeconds)*1000<MAX_TX_MS?uint32_t(rfTotSeconds)*1000:MAX_TX_MS);
}
void poll(){
 if(sid.load()&&!txPermitted(codec.load()))cancel();
 if(sid.load()&&!prepared.load()&&!fresh(millis(),pressedAt.load(),3500)){err=7;cancel();}
 if(!sid.load()&&!hw.load()&&!air.load()&&stage.load())txCheckpoint(0);
 if(draining()&&!drainPermitted(tailCodec.load(),tailSid.load()))finishDrain(tailSid.load());
 if(!safe()){if(sid.load()||draining())cancel();if(!hw.load())dropBuffers();return;}
 // A monitor is a background service; otherwise the queues live only with terminal focus / active work.
 if(!W4BScreen::needQueues(focus.load(),flag(2),hw.load(),sid.load()!=0,draining(),air.load(),testing.load())){if(allocated.load())dropBuffers();return;}
 if(!allocated.load()){static uint32_t last=0;if(!last||millis()-last>=1000){last=millis();allocate();}}
}
bool wantsVoice(){return !testing.load()&&safe()&&allocated.load()&&flag(2)&&!sid.load()&&!draining()&&!air.load();}
void voice(unsigned c,const uint8_t*data,unsigned len){
 // Called by radio core: bounded binary copies only. No audio processing, network or allocation.
 if(!wantsVoice())return;unsigned sz=W4BVocoder::bytes(c);if(!sz||len%sz)return;
 uint32_t now=millis();
 portENTER_CRITICAL(&mux);
 if(b&&!sid.load()&&!draining()&&!air.load()){
  if(!lastVoice.load()||!fresh(now,lastVoice.load(),800))b->in.clear();
  for(unsigned i=0;i<len;i+=sz){Coded x{};x.codec=c;x.at=now;memcpy(x.data.b,data+i,sz);
   if(b->in.n==48)drop++;b->in.push(x);}
  lastVoice=now?now:1;
 }
 portEXIT_CRITICAL(&mux);
}
bool recording(){return sid.load()&&txPermitted(codec.load())&&micOk.load()&&prepared.load();}
bool needHardware(){return safe()&&allocated.load()&&(sid.load()&&txPermitted(codec.load())||(flag(2)&&lastVoice.load()&&fresh(millis(),lastVoice.load(),850)));}
bool ownsAudio(){return testing.load()||needHardware()||hw.load();}
void onAir(bool active){air=active;}
void hardware(bool ready,bool mic){micOk=ready&&mic;hw=ready;if(!ready)prepared=false;}
void audioFault(uint8_t code){err=code;}
void closeAudioWorker(){free(pcm);pcm=nullptr;prepared=false;clearMeter();W4BVocoder::destroy(engine);engine=nullptr;engineCodec=0;engineSession=0;second=primed=false;decodedAt=0;}
bool playback(Pcm& p){
 if(!wantsVoice())return false;
 if(second){memcpy(p.s,pcm+160,PCM_BYTES);second=false;return true;}
 Coded x{};bool ok=false;
 portENTER_CRITICAL(&mux);
 if(b){
  if(!primed&&b->in.n>=3)primed=true;
  if(!primed&&b->in.n&&lastVoice.load()&&millis()-lastVoice.load()>120)primed=true;
  if(primed){ok=b->in.pop(x);if(!ok)primed=false;}
 }
 portEXIT_CRITICAL(&mux);
 if(!ok)return false;
 if(!fresh(millis(),x.at,1500)){drop++;return false;}
 if(decodedAt&&!fresh(x.at,decodedAt,750))closeAudioWorker();
 decodedAt=x.at;
 if(!ensureEngine(x.codec,false,0))return false;
 uint32_t before=micros();unsigned n=W4BVocoder::decode(engine,x.data.b,pcm);elapsed(before);
 if(n!=160&&n!=320)return false;
 memcpy(p.s,pcm,PCM_BYTES);second=n==320;return true;
}
bool prepareTx(){
 uint32_t session=sid.load();unsigned c=codec.load();
 if(!session||!txPermitted(c))return false;
 // Allocate all codec state and workspace in PSRAM before microphone is marked ready.
 if(!ensureEngine(c,true,session)||!txPermitted(c)||sid.load()!=session){cancel();return false;}
 txAgc.reset();prepared=true;return true;
}
void capture(const Pcm&p){
 if(!recording())return;
 uint32_t session=sid.load();unsigned c=codec.load();
 if(!prepared.load()||!engine||!engineTx||engineSession!=session||engineCodec!=c){err=2;cancel();return;}
 Pcm scaled=p;auto r=txAgc.apply(scaled.s,SAMPLES,gain.load(),interop().txAgc,c);reportMeter(r,true);
 nMic++;Enc e{};uint32_t before=micros();bool ready=W4BVocoder::encode(engine,scaled.s,e.b);elapsed(before);
 if(!ready||!txPermitted(c)||sid.load()!=session)return;
 portENTER_CRITICAL(&mux);if(b&&sid.load()==session){if(b->enc.n==35)drop++;b->enc.push(e);}portEXIT_CRITICAL(&mux);
}
void played(){nPlay++;}
bool encoded(unsigned c,Enc&e){if(!txPermitted(c))return false;bool ok=false;portENTER_CRITICAL(&mux);if(b&&sid.load())ok=b->enc.pop(e);portEXIT_CRITICAL(&mux);return ok;}
unsigned encodedCount(unsigned c){if(!txPermitted(c))return 0;unsigned n=0;portENTER_CRITICAL(&mux);if(b)n=b->enc.n;portEXIT_CRITICAL(&mux);return n;}
Status status(){return {flag(1),flag(2),flag(4),allocated.load(),sid.load()!=0,hw.load(),micOk.load(),air.load(),codec.load(),uint8_t(62),uint8_t(TX_AMBE|TX_IMBE|TX_C2),sid.load(),nPlay.load(),nMic.load(),drop.load(),gain.load(),ysfWide.load()!=0,err.load(),costUs.load(),useAgc.load(),stage.load(),txHeap.load(),txLargest.load(),txStack.load()};}
}
#endif
