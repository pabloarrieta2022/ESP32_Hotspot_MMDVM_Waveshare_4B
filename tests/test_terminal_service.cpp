#include "src/display/w4b_terminal.h"
#include "src/mmdvm/mmdvm_mode.h"
#include "src/display/w4b_ui_settings.h"
#include "src/system/w4b_ota.h"
#include <esp_heap_caps.h>
#include <cassert>
#include <cstring>
#include <cstdio>
uint32_t testNow=1000,hostTg=0;uint8_t mmdvmActiveMode=MMDVM_MODE_YSF;bool switching=false,linked=true;uint16_t rfTotSeconds=180;
namespace W4BUI {bool memory=true,busy=false;}
namespace W4BOta{int phase=Idle;}
int main(){
 using namespace W4BTerminal;begin();assert(!status().enabled&&!wantsVoice()&&status().agc);assert(setAgc(false)&&!status().agc);begin();assert(!status().agc);assert(setAgc(true)&&status().agc);
 assert(configure(true,true,true));W4BUI::memory=false;poll();assert(!status().ready);W4BUI::memory=true;failAlloc=true;testNow+=1001;poll();assert(!status().ready);failAlloc=false;testNow+=1001;poll();assert(status().ready&&wantsVoice());
 uint8_t code[27]{};voice(5,code,sizeof code);assert(needHardware());Pcm p{};assert(playback(p));assert(!recording());closeAudioWorker();
 W4BUI::busy=true;press(true);assert(!status().held);W4BUI::busy=false;press(true);assert(!status().held);press(false);
 press(true);uint32_t s=status().session;assert(s&&status().codec==5&&txPermitted(5)&&!recording()&&!wantsVoice());
 hardware(true,false);assert(!recording());assert(prepareTx());hardware(true,true);assert(recording());capture(p);capture(p);assert(status().captured==2&&meter().active&&meter().tx);assert(!setAgc(false));
 Enc e{};assert(encoded(5,e));press(false);assert(!txPermitted(5)&&!recording()&&!encoded(5,e));hardware(false,false);closeAudioWorker();assert(!meter().active);
 press(true);assert(status().held);testNow+=HOLD_MS+1;poll();assert(!status().held);press(true);assert(!status().held);press(false);
 assert(audioOptions(80,true));press(true);assert(status().codec==3);W4BOta::phase=W4BOta::Update;poll();assert(!status().held);press(false);W4BOta::phase=W4BOta::Idle;testNow+=1001;poll();
 mmdvmActiveMode=MMDVM_MODE_DMR;press(true);assert(!status().held);press(false);hostTg=7227;press(true);assert(status().codec==5);hostTg=0;poll();assert(!status().held);press(false);
 mmdvmActiveMode=MMDVM_MODE_M17;press(true);assert(status().codec==1);switching=true;poll();assert(!status().held);press(false);switching=false;
 setFocus(true);assert(txFocus());setFocus(false);assert(!txFocus());
 mmdvmActiveMode=MMDVM_MODE_YSF;testNow+=1000;poll();press(true);assert(status().held);W4BUI::memory=false;assert(!prepareTx()&&!status().held&&status().error);W4BUI::memory=true;press(false);closeAudioWorker();hardware(false,false);testNow+=1000;poll();
 setLocalTest(true);press(true);assert(!status().held&&!wantsVoice()&&!txPermitted(3)&&ownsAudio());press(false);setLocalTest(false);assert(wantsVoice());
 // Fresh normal release of an already on-air YSF call drains only preencoded voice.
 assert(setInterop({false,true,23,2}));auto opt=interop();assert(opt.dgid==23&&opt.mic==2&&!opt.legacy&&opt.txAgc);
 begin();assert(interop().dgid==23&&interop().mic==2);
 press(true);s=status().session;assert(s&&prepareTx());hardware(true,true);for(int i=0;i<9;i++)capture(p);
 assert(encodedCount(3)>=5);onAir(true);press(false);assert(draining()&&!recording()&&!txPermitted(3)&&!wantsVoice());
 Enc tail{};assert(!drainEncoded(3,s+1,tail));assert(drainEncoded(3,s,tail));assert(!setInterop({true,false,0,0}));
 W4BOta::phase=W4BOta::Update;assert(!drainPermitted(3,s));poll();assert(!draining());W4BOta::phase=W4BOta::Idle;
 hardware(false,false);onAir(false);closeAudioWorker();testNow+=1000;poll();
 // Monitor OFF releases terminal PSRAM queues outside its foreground; ON retains the service.
 assert(configure(true,false,true));setFocus(false);poll();assert(!status().ready&&!wantsVoice());
 setFocus(true);testNow+=1001;poll();assert(status().ready);setFocus(false);poll();assert(!status().ready);
 assert(configure(true,true,true));testNow+=1001;poll();assert(status().ready&&wantsVoice());
 puts("PASS: persisted interoperability settings, bounded YSF drain lease, OTA cancellation, foreground terminal unloading and background monitor");
 assert(configure(false,false,false));poll();assert(!wantsVoice()&&!status().ready);closeAudioWorker();
 puts("PASS native terminal: real vocoder, RAM guard, physical PTT, RX/TX exclusion, OTA, mode change, explicit DMR TG, release and timeout");
}
