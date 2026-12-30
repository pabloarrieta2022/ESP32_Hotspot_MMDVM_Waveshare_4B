#include "src/mmdvm/mmdvm_mode.h"
#include "src/mmdvm/mmdvm_ysf.h"
#include "src/display/w4b_local_hw.h"
#include "src/display/w4b_power.h"
#include "src/display/w4b_terminal.h"
#include "src/display/w4b_mic_pcm.h"
#include "src/display/w4b_ui_settings.h"
#include "src/display/w4b_voice_data.h"
#include "src/display/w4b_audio_gain.h"
#include "src/system/system_logger.h"
#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <driver/i2s_std.h>
#include <esp_heap_caps.h>
#include <sys/time.h>
#include "src/display/w4b_desktop.h"
#include "src/system/system_ntp.h"
#include "es8311/es8311.h"
#include <es7210_adc.h>
#include "src/display/w4b_vocoder.h"
#include <atomic>
#include <freertos/queue.h>
#include <freertos/idf_additions.h>
#include <esp_attr.h>
#include <esp_system.h>
#include <cmath>
#include "src/system/system_activity.h"
#include "src/system/w4b_ota.h"
#include "src/system/w4b_health.h"
#include <algorithm>
#include <Preferences.h>
#include <time.h>
namespace W4BUI {
namespace {
Arduino_XCA9554SWSPI* expander=nullptr;
i2s_chan_handle_t txChannel=nullptr;
int16_t* audioSamples=nullptr;
std::atomic<bool> testAudio{false},queuedAudio{false};
std::atomic<uint8_t> audioReason{0};
QueueHandle_t audioQueue=nullptr;
std::atomic<uint32_t> playingEnabled{0},audioOK{0},imuOK{0};
std::atomic<uint32_t> volumeIndex{50};
int codecApplied=-1; // I2C accessed only on the display/hardware service task
std::atomic<uint32_t> speak{0};
bool imuEnabled=false,calibrated=false,imuTried=false,storedNeutral=false,calPending=false;
std::atomic<bool> callCue{false};
std::atomic<uint32_t> rtcEpoch{0},rtcAt{0};uint32_t lastAux=0;uint32_t rtcSaved=0;
std::atomic<bool> stopAudio{false},audioExited{false};
uint32_t lastAudioAttempt=0,lastAudioTouch=0,pendingAt=0;int pendingCue=-1;
std::atomic<bool> audioPlaying{false};
uint8_t imuAddress=0;
float neutralX=0,neutralY=0,fx=0,fy=0;
uint32_t lastImu=0;
Tilt tilt{false,0,0};
bool readRegs(uint8_t addr,uint8_t reg,uint8_t *out,size_t n) {
 Wire.beginTransmission(addr);Wire.write(reg);
 if(Wire.endTransmission(false)!=0)return false;
 if(Wire.requestFrom(addr,n)!=n)return false;
 for(size_t i=0;i<n;i++)out[i]=Wire.read();return true;
}
bool writeReg(uint8_t a,uint8_t reg,uint8_t val){Wire.beginTransmission(a);Wire.write(reg);Wire.write(val);return Wire.endTransmission()==0;}
void audioTask(void*){
 uint8_t event=0;
 int16_t* samples=audioSamples;
 for(;;){
  if(xQueueReceive(audioQueue,&event,pdMS_TO_TICKS(200))!=pdTRUE){if(stopAudio.load())break;continue;}
  if(stopAudio.load())break;
  bool audibleCall=event==uint8_t(Cue::CALL)||event==uint8_t(Cue::END)||event==uint8_t(Cue::FAVORITE);if(!playingEnabled.load()||(radioBusy()&&!audibleCall))continue;
  audioPlaying.store(true);
  uint8_t volume=W4BAudioGain::index(volumeIndex.load());
  const int amplitude=W4BAudioGain::amplitude(volume);
  bool voice=speak.load()&&event>0&&event<=uint8_t(Cue::START)&&VOICE_CUES[event].length>0;
  uint32_t count=voice?VOICE_CUES[event].length*2:((audibleCall?180:event==uint8_t(Cue::CLICK)?45:80)*16);
  bool wrote=false,writeError=false;
  for(uint32_t start=0;start<count&&playingEnabled.load()&&!stopAudio.load()&&(!radioBusy()||audibleCall)&&!uxQueueMessagesWaiting(audioQueue);start+=128){
   int n=std::min(uint32_t(128),count-start);
   for(int i=0;i<n;i++){
    unsigned pos=start+i;int v;
    if(voice)v=(int(VOICE_PCM[VOICE_CUES[event].offset+pos/2])-128)*amplitude/104;
    else {
     float env=std::min(1.f,std::min(pos/82.f,(count-pos)/120.f));
     int hz=event==uint8_t(Cue::FAVORITE)?(pos<count/3?700:pos<count*2/3?950:1250):audibleCall?(pos<count/2?(event==uint8_t(Cue::CALL)?650:1100):(event==uint8_t(Cue::CALL)?1100:650)):event==uint8_t(Cue::OFF)?440:(event==uint8_t(Cue::ON)?1100:700+event*50);
     v=int(amplitude*env*sinf(2*3.14159265f*hz*pos/16000.f));
    }
    samples[i*2]=samples[i*2+1]=W4BAudioGain::saturate(v);
   }
   size_t written=0;if(i2s_channel_write(txChannel,samples,n*4,&written,100)!=ESP_OK||written!=size_t(n*4)){audioReason.store(6);writeError=true;break;}wrote=true;
  }
  // Zero tail to avoid leaving a DC sample in the codec and tame clicks.
  if(!stopAudio.load()){memset(samples,0,128*4);size_t written=0;i2s_channel_write(txChannel,samples,128*4,&written,100);}
  if(wrote&&!writeError)audioReason.store(9);
  audioPlaying.store(false);
 }
 audioExited.store(true);vTaskDelete(nullptr);
}
void closeAudio(){codecApplied=-1;if(txChannel){i2s_channel_disable(txChannel);i2s_del_channel(txChannel);txChannel=nullptr;}free(audioSamples);audioSamples=nullptr;}
bool initAudio(){
 // TX only, smaller DMA chain (3 * 128 * 4 = 1536 bytes), PSRAM synthesis buffer.
 Wire.beginTransmission(0x18);if(Wire.endTransmission()!=0){audioReason.store(3);return false;}
 audioSamples=(int16_t*)heap_caps_malloc(128*4,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(!audioSamples){audioReason.store(1);return false;}
 i2s_chan_config_t c=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO,I2S_ROLE_MASTER);c.dma_desc_num=3;c.dma_frame_num=128;c.auto_clear=true;
 i2s_std_config_t stdcfg={};stdcfg.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(16000);stdcfg.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO);
 stdcfg.gpio_cfg.mclk=GPIO_NUM_5;stdcfg.gpio_cfg.bclk=GPIO_NUM_16;stdcfg.gpio_cfg.ws=GPIO_NUM_7;stdcfg.gpio_cfg.dout=GPIO_NUM_6;stdcfg.gpio_cfg.din=I2S_GPIO_UNUSED;
 if(i2s_new_channel(&c,&txChannel,nullptr)!=ESP_OK||i2s_channel_init_std_mode(txChannel,&stdcfg)!=ESP_OK||i2s_channel_enable(txChannel)!=ESP_OK){closeAudio();audioReason.store(4);return false;}
 es8311_handle_t h=es8311_create(0,ES8311_ADDRRES_0);if(!h){closeAudio();audioReason.store(3);return false;}
 es8311_clock_config_t clk{};clk.mclk_from_mclk_pin=true;clk.mclk_frequency=16000*256;clk.sample_frequency=16000;
 bool ok=es8311_init(h,&clk,ES8311_RESOLUTION_16,ES8311_RESOLUTION_16)==ESP_OK&&
    es8311_sample_frequency_config(h,clk.mclk_frequency,clk.sample_frequency)==ESP_OK&&es8311_voice_volume_set(h,W4BAudioGain::codec(volumeIndex.load()),nullptr)==ESP_OK&&es8311_voice_mute(h,false)==ESP_OK;
 es8311_delete(h);if(!ok){closeAudio();audioReason.store(3);return false;}
 codecApplied=W4BAudioGain::codec(volumeIndex.load());
 audioQueue=xQueueCreate(1,sizeof(uint8_t));if(!audioQueue){closeAudio();audioReason.store(1);return false;}
 stopAudio.store(false);audioExited.store(false);
 if(xTaskCreatePinnedToCore(audioTask,"W4B chime",4096,nullptr,1,nullptr,1)!=pdPASS){vQueueDelete(audioQueue);audioQueue=nullptr;closeAudio();audioReason.store(1);return false;}
 audioReason.store(5);return true;
}
// A separate short-lived half-duplex I2S session. Only this LCD task owns codec I2C.
i2s_chan_handle_t terminalChannel=nullptr;
int16_t* terminalSamples=nullptr;
bool terminalMic=false,terminalClaim=false;
std::atomic<bool> terminalStop{false},terminalExited{true};
uint32_t lastTerminalAttempt=0;
// Original Espressif ES7210 driver (esp_codec_dev 1.5.2); share existing Wire bus.
constexpr uint8_t MIC_ADDR=0x40;
const audio_codec_if_t* micAdc=nullptr;
bool micBusOpen(const audio_codec_ctrl_if_t*){return true;}
int micRead(const audio_codec_ctrl_if_t*,int reg,int regLen,void*data,int n){
 if(!data||reg<0||reg>255||regLen!=1||n!=1)return ESP_CODEC_DEV_INVALID_ARG;
 return readRegs(MIC_ADDR,uint8_t(reg),static_cast<uint8_t*>(data),1)?ESP_CODEC_DEV_OK:ESP_CODEC_DEV_READ_FAIL;
}
int micWrite(const audio_codec_ctrl_if_t*,int reg,int regLen,void*data,int n){
 if(!data||reg<0||reg>255||regLen!=1||n!=1)return ESP_CODEC_DEV_INVALID_ARG;
 return writeReg(MIC_ADDR,uint8_t(reg),*static_cast<uint8_t*>(data))?ESP_CODEC_DEV_OK:ESP_CODEC_DEV_WRITE_FAIL;
}
const audio_codec_ctrl_if_t micCtrl={nullptr,micBusOpen,micRead,micWrite,nullptr};
void adcOff(){if(micAdc){audio_codec_delete_codec_if(micAdc);micAdc=nullptr;}}
bool adcEnable(){
 // SDOUT1 carries the two physical mics, not ADC3 speaker echo reference.
 Wire.beginTransmission(MIC_ADDR);if(Wire.endTransmission()!=0)return false;
 es7210_codec_cfg_t cfg{};cfg.ctrl_if=&micCtrl;cfg.master_mode=false;
 cfg.mic_selected=ES7210_SEL_MIC1|ES7210_SEL_MIC2;cfg.mclk_src=ES7210_MCLK_FROM_PAD;cfg.mclk_div=256;
 micAdc=es7210_codec_new(&cfg);if(!micAdc){Serial.println("[W4B MIC] Espressif ES7210 open failed");return false;}
 esp_codec_dev_sample_info_t fs{};fs.sample_rate=16000;fs.bits_per_sample=16;fs.channel=2;fs.channel_mask=3;fs.mclk_multiple=256;
 bool ok=micAdc->set_fs(micAdc,&fs)==ESP_CODEC_DEV_OK&&
   micAdc->enable(micAdc,true)==ESP_CODEC_DEV_OK&&
   micAdc->set_mic_gain(micAdc,30.0f)==ESP_CODEC_DEV_OK&&
   micAdc->mute_mic(micAdc,false)==ESP_CODEC_DEV_OK;
 int analog=0,fmt=0,route=0,g1=0,g2=0,m1=0,m2=0;
 const uint8_t regs[]={0x40,0x11,0x12,0x43,0x44,0x14,0x15};
 int* vals[]={&analog,&fmt,&route,&g1,&g2,&m1,&m2};
 for(unsigned i=0;i<sizeof(regs);i++)if(micAdc->get_reg(micAdc,regs[i],vals[i])!=ESP_CODEC_DEV_OK)ok=false;
 ok=ok&&analog==0x43&&(fmt&0x63)==0x60&&route==0&&(g1&0x1f)==0x1a&&(g2&0x1f)==0x1a&&!(m1&3)&&!(m2&3);
 Serial.printf("[W4B MIC] Espressif ES7210 1.5.2 %s R40=%02X FMT=%02X ROUTE=%02X GAIN=%02X/%02X MUTE=%02X/%02X\n",
   ok?"ON":"FAIL",analog,fmt,route,g1,g2,m1,m2);
 if(!ok)adcOff();return ok;
}
constexpr unsigned MIC_TEST_FRAMES=100; // 2 seconds
constexpr size_t RAW_TEST_BYTES=MIC_TEST_FRAMES*1280;
std::atomic<uint8_t> micPhase{0};
std::atomic<MicTestKind> micKind{MicTestKind::PCM8};
std::atomic<uint32_t> micLevels{0},micPeaks{0},micFlags{0},micFrames{0};
W4BTerminal::Pcm* micBuffer=nullptr;int16_t* micRawBuffer=nullptr;uint32_t micTestAt=0;
bool terminalSelfTest=false;
void resetMicStats(){micLevels=micPeaks=micFlags=micFrames=0;}
void reportMic(const W4BMic::Levels&l){micLevels=uint32_t(l.leftRms)|(uint32_t(l.rightRms)<<16);const uint32_t peaks=micPeaks.load();micPeaks=uint32_t(std::max<uint16_t>(uint16_t(peaks),l.leftPeak))|(uint32_t(std::max<uint16_t>(uint16_t(peaks>>16),l.rightPeak))<<16);micFlags=uint32_t(l.channel)|(uint32_t(l.clips)<<8);micFrames.fetch_add(1);}
constexpr size_t TX_STACK_BYTES=12288,TX_FREE_BEFORE=29000,TX_BLOCK_BEFORE=14000,TX_DMA_BEFORE=5000,TX_RESERVE_AFTER=10000;
constexpr uint32_t TX_MIN_STACK=1536;
void txMeasure(uint8_t step){
 W4BTerminal::txCheckpoint(step,heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
  heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),uxTaskGetStackHighWaterMark(nullptr));
}
void terminalAudioTask(void*){
 using namespace W4BTerminal;unsigned underrun=0,slow=0,settle=10,invalid=0,testPos=0;W4BAgc::Processor agc;W4BMic::Convert converter;
 const bool test=terminalSelfTest;const unsigned selectedMic=W4BTerminal::interop().mic;
 const MicTestKind kind=micKind.load();const bool raw=test&&kind==MicTestKind::PCM16;
 uint32_t lastSample=millis();
 if(terminalMic&&!test){
  txMeasure(3);
  if(!resources(TX_RESERVE_AFTER,3000,131072)){audioFault(5);cancel();terminalStop=true;}
  else if(!prepareTx()){if(status().error==0)audioFault(7);cancel();terminalStop=true;}
  else if(!terminalStop.load()&&status().held){hardware(true,true);txMeasure(4);}
  else terminalStop=true;
 }
 while(!terminalStop.load()){
  if(test&&micPhase.load()!=(terminalMic?1:2))break;
  if(terminalMic){
   if(!test&&!recording())break;
   size_t got=0;esp_err_t err=i2s_channel_read(terminalChannel,terminalSamples,1280,&got,45);
   if(terminalStop.load()||(!test&&!recording())||(test&&micPhase.load()!=1))break;
   if(err==ESP_OK&&got==1280){
    lastSample=millis();
    if(uxTaskGetStackHighWaterMark(nullptr)<TX_MIN_STACK){audioFault(6);if(test)micPhase=4;else cancel();break;}
    if(!resources(TX_RESERVE_AFTER,2500)){audioFault(5);if(test)micPhase=4;else cancel();break;}
    Pcm p{};auto l=raw?W4BMic::measureRaw(terminalSamples):converter.process(terminalSamples,p,selectedMic);
    if(settle){--settle;vTaskDelay(1);continue;} // discard power-up transient
    reportMic(l);
    if(!raw&&(l.flat||l.overload)){if(++invalid>=6){audioFault(l.overload?11:10);if(test)micPhase=4;else cancel();break;}memset(p.s,0,sizeof p.s);}
    else invalid=0;
    if(test){
     if(raw)memcpy(micRawBuffer+testPos*640,terminalSamples,1280);else micBuffer[testPos]=p;
     ++testPos;W4BAgc::Result m{};
     if(raw){m.input.rms=std::max(l.leftRms,l.rightRms);m.input.peak=std::max(l.leftPeak,l.rightPeak);m.input.clipped=l.clips;m.output=m.input;}
     else m.input=m.output=W4BAgc::measure(p.s,SAMPLES);reportMeter(m,true);
     if(testPos==MIC_TEST_FRAMES){const uint32_t pk=micPeaks.load();Serial.printf("[W4B MIC] Test 2s peak L/R=%u/%u frames=%lu\n",unsigned(uint16_t(pk)),unsigned(uint16_t(pk>>16)),(unsigned long)micFrames.load());uint8_t want=1;micPhase.compare_exchange_strong(want,2);break;}
    }else{
     if(!slow&&status().txStage!=5)txMeasure(5);capture(p);
     static uint32_t diagAt=0;auto now=millis();if(now-diagAt>=500){diagAt=now;txMeasure(5);}
     if(uxTaskGetStackHighWaterMark(nullptr)<TX_MIN_STACK){audioFault(6);cancel();break;}
     if(status().codecUs>40000u){if(++slow>=4){audioFault(9);cancel();break;}}else slow=0;
    }
    vTaskDelay(1);
   }else{if(millis()-lastSample>500){audioFault(10);if(test)micPhase=4;else cancel();break;}vTaskDelay(1);}
  }else{
   const unsigned total=raw?MIC_TEST_FRAMES*2:MIC_TEST_FRAMES;
   bool got=false;
   if(raw){
    got=testPos<total;
    if(got){
     const unsigned channel=testPos/MIC_TEST_FRAMES;
     if(testPos%MIC_TEST_FRAMES==0){agc.reset();Serial.printf("[W4B MIC] PCM16 playback ADC%u\n",channel+1);}
     int16_t samples[320];const int16_t*src=micRawBuffer+(testPos%MIC_TEST_FRAMES)*640;
     for(unsigned i=0;i<320;i++)samples[i]=src[i*2+channel];
     auto level=agc.apply(samples,320,std::min<uint32_t>(65u,volumeIndex.load()),agcEnabled());
     reportMeter(level,false);
     for(unsigned i=0;i<320;i++)terminalSamples[i*2]=terminalSamples[i*2+1]=samples[i];
    }
   }else{
    Pcm p{};got=test?(testPos<MIC_TEST_FRAMES):playback(p);
    if(test&&got)p=micBuffer[testPos];
    auto level=agc.apply(p.s,SAMPLES,test?std::min<uint32_t>(65u,volumeIndex.load()):volumeIndex.load(),agcEnabled());
    if(got)reportMeter(level,false);
    for(unsigned i=0;i<SAMPLES;i++){int16_t v=p.s[i];auto*q=terminalSamples+4*i;q[0]=q[1]=q[2]=q[3]=v;}
   }
   size_t written=0;bool ok=i2s_channel_write(terminalChannel,terminalSamples,1280,&written,45)==ESP_OK&&written==1280;
   if(test){
    if(ok&&got){lastSample=millis();if(++testPos>=total){uint8_t want=2;micPhase.compare_exchange_strong(want,3);break;}}
    else if(millis()-lastSample>500){micPhase=4;audioFault(4);break;}
   }else if(ok&&got)played();
   else if(!got&&++underrun>6){underrun=0;vTaskDelay(pdMS_TO_TICKS(5));}
  }
 }
 W4BHealth::stackSample(W4BHealth::AUDIO);
 if(terminalMic&&!test){if(!draining())cancel();txMeasure(6);}
 closeAudioWorker();terminalExited=true;vTaskDelete(nullptr);
}
void closeTerminal(){
 expander->digitalWrite(3,LOW);
 if(terminalMic)adcOff();
 if(terminalChannel){i2s_channel_disable(terminalChannel);i2s_del_channel(terminalChannel);terminalChannel=nullptr;}
 free(terminalSamples);terminalSamples=nullptr;W4BTerminal::hardware(false,false);
 if(terminalClaim){releaseTransient(SOUND);terminalClaim=false;}
}
bool initTerminal(bool mic,bool test=false){
 terminalMic=mic;terminalSelfTest=test;terminalSamples=(int16_t*)heap_caps_malloc(1280,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(!terminalSamples)return false;
 i2s_chan_config_t c=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO,I2S_ROLE_MASTER);c.dma_desc_num=3;c.dma_frame_num=160;c.auto_clear=true;
 i2s_std_config_t cfg={};cfg.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(16000);cfg.clk_cfg.mclk_multiple=I2S_MCLK_MULTIPLE_256;cfg.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO);cfg.slot_cfg.slot_mask=I2S_STD_SLOT_BOTH;
 cfg.gpio_cfg.mclk=GPIO_NUM_5;cfg.gpio_cfg.bclk=GPIO_NUM_16;cfg.gpio_cfg.ws=GPIO_NUM_7;cfg.gpio_cfg.dout=mic?I2S_GPIO_UNUSED:GPIO_NUM_6;cfg.gpio_cfg.din=mic?GPIO_NUM_15:I2S_GPIO_UNUSED;
 if(i2s_new_channel(&c,mic?nullptr:&terminalChannel,mic?&terminalChannel:nullptr)!=ESP_OK||i2s_channel_init_std_mode(terminalChannel,&cfg)!=ESP_OK||i2s_channel_enable(terminalChannel)!=ESP_OK)return false;
 if(mic){resetMicStats();if(!adcEnable()){W4BTerminal::audioFault(10);return false;}}
 else{
  auto h=es8311_create(0,ES8311_ADDRRES_0);if(!h)return false;
  es8311_clock_config_t clk{};clk.mclk_from_mclk_pin=true;clk.mclk_frequency=4096000;clk.sample_frequency=16000;
  bool ok=es8311_init(h,&clk,ES8311_RESOLUTION_16,ES8311_RESOLUTION_16)==ESP_OK&&es8311_sample_frequency_config(h,clk.mclk_frequency,clk.sample_frequency)==ESP_OK&&es8311_voice_volume_set(h,100,nullptr)==ESP_OK&&es8311_voice_mute(h,false)==ESP_OK;
  es8311_delete(h);if(!ok)return false;
 }
 terminalStop=false;terminalExited=false;W4BTerminal::hardware(true,false);
 const bool m17=!test&&mmdvmActiveMode==MMDVM_MODE_M17;const size_t stack=m17?24576u:(mic?TX_STACK_BYTES:8192u);
 if(m17&&(!resources(stack+16000,stack+2048,262144))){W4BTerminal::audioFault(5);terminalExited=true;return false;}
 if(xTaskCreatePinnedToCore(terminalAudioTask,"W4B terminal",stack,nullptr,2,nullptr,1)!=pdPASS){terminalExited=true;W4BTerminal::hardware(false,false);return false;}
 if(!mic)expander->digitalWrite(3,HIGH);return true;
}
void serviceTerminal(){
 using namespace W4BTerminal;W4BTerminal::poll();
 const bool test=localTest();
 if(test&&(radioBusy()||W4BOta::state()!=W4BOta::Idle||runtimePaused(SOUND)||!status().enabled||millis()-micTestAt>15000u))micPhase=4;
 if(runtimePaused(SOUND)&&(status().held||draining()))cancel();
 uint8_t phase=micPhase.load();
 bool need=test?(phase==1||phase==2):needHardware()&&!runtimePaused(SOUND);
 bool mic=test?phase==1:status().held;
 if(terminalChannel&&(!need||mic!=terminalMic||!resources(10000,3000))){
  if(terminalMic&&mic&&!resources(10000,3000)){audioFault(5);if(test)micPhase=4;else cancel();}
  expander->digitalWrite(3,LOW);terminalStop=true;W4BTerminal::hardware(true,false);
 }
 if(terminalChannel&&terminalExited.load())closeTerminal();
 if(test&&!terminalChannel&&micPhase.load()>=3){
  if(W4BOta::state()==W4BOta::Idle)W4BHealth::checkpoint(W4BHealth::IDLE,0);
  if(micBuffer)memset(micBuffer,0,sizeof(Pcm)*MIC_TEST_FRAMES);free(micBuffer);micBuffer=nullptr;
  if(micRawBuffer)memset(micRawBuffer,0,RAW_TEST_BYTES);free(micRawBuffer);micRawBuffer=nullptr;setLocalTest(false);return;
 }
 if(test){phase=micPhase.load();need=phase==1||phase==2;mic=phase==1;}
 else{need=needHardware()&&!runtimePaused(SOUND);mic=status().held;}
 if(!need||audioQueue||terminalChannel)return;
 if(lastTerminalAttempt&&millis()-lastTerminalAttempt<700)return;
 if(mic){
  if(!test)txCheckpoint(2,heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),0);
  if(!resources(TX_FREE_BEFORE,TX_BLOCK_BEFORE,196608)||heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA)<TX_DMA_BEFORE){audioFault(5);if(test)micPhase=4;else cancel();return;}
 }else if(!resources(22000,9000,131072)){audioFault(3);if(test)micPhase=4;return;}
 if(!claimTransient(SOUND))return;
 terminalClaim=true;lastTerminalAttempt=millis();if(mic||status().error<5||test)audioFault(0);
 if(!initTerminal(mic,test)){if(!status().error)audioFault(4);closeTerminal();if(test)micPhase=4;else if(mic)cancel();}
 else {lastTerminalAttempt=0;}
}
float rate(float x){
 const float dead=4.f;float m=fabsf(x);if(m<=dead)return 0;
 return std::copysign(std::min(60.f,(m-dead)*1.8f),x);
}
}
bool audioQuiescentForOta(){return !audioQueue&&!terminalChannel&&!W4BTerminal::localTest();}
bool requestMicTest(MicTestKind kind){
 using namespace W4BTerminal;
 if(localTest()||!status().enabled||radioBusy()||ownsAudio()||W4BOta::state()!=W4BOta::Idle||runtimePaused(SOUND)){audioFault(7);return false;}
 if(!resources(29000,14000,196608)){audioFault(5);return false;}
 if(kind!=MicTestKind::PCM16&&kind!=MicTestKind::PCM8)return false;
 if(kind==MicTestKind::PCM16){micRawBuffer=(int16_t*)heap_caps_malloc(RAW_TEST_BYTES,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(!micRawBuffer){audioFault(5);return false;}}
 else{micBuffer=(Pcm*)heap_caps_malloc(sizeof(Pcm)*MIC_TEST_FRAMES,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(!micBuffer){audioFault(5);return false;}}
 micKind=kind;
 W4BHealth::checkpoint(W4BHealth::PCM,1);resetMicStats();audioFault(0);micTestAt=millis();setLocalTest(true);micPhase=1;return true;
}
void cancelMicTest(){if(W4BTerminal::localTest())micPhase=4;}
uint8_t micTestState(){return micPhase.load();}
MicTestKind micTestKind(){return micKind.load();}
MicStats micStats(){auto a=micLevels.load(),b=micPeaks.load(),c=micFlags.load();return {uint16_t(a),uint16_t(a>>16),uint16_t(b),uint16_t(b>>16),uint16_t(c>>8),uint8_t(c),micFrames.load()};}
static time_t utcFromTm(const tm&t){int yr=t.tm_year+1900;auto leap=[](int y){return y%4==0&&(y%100!=0||y%400==0);};int days=0;for(int y=1970;y<yr;y++)days+=365+leap(y);static const int lens[]={31,28,31,30,31,30,31,31,30,31,30,31};for(int m=0;m<t.tm_mon;m++)days+=lens[m]+(m==1&&leap(yr));if(t.tm_mday>lens[t.tm_mon]+(t.tm_mon==1&&leap(yr)))return 0;days+=t.tm_mday-1;return time_t(days)*86400+t.tm_hour*3600+t.tm_min*60+t.tm_sec;}
static int bcd(uint8_t v){return (v>>4)*10+(v&15);}
static uint8_t makeBcd(int v){return (v/10)*16+v%10;}
void pollAux(){
 uint32_t now=millis();if(lastAux&&now-lastAux<10000)return;lastAux=now;
 W4BPower::poll();
 // PCF85063 UTC, oscillator-stop flag must be clear. Never set system clock from an unverified RTC.
 uint8_t r[7];auto validBcd=[](uint8_t v){return (v&15)<10&&(v>>4)<10;};
 if(readRegs(0x51,4,r,7)&&!(r[0]&0x80)&&validBcd(r[0]&0x7f)&&validBcd(r[1]&0x7f)&&validBcd(r[2]&0x3f)&&validBcd(r[3]&0x3f)&&validBcd(r[5]&0x1f)&&validBcd(r[6])){
  tm t{};t.tm_sec=bcd(r[0]&0x7f);t.tm_min=bcd(r[1]&0x7f);t.tm_hour=bcd(r[2]&0x3f);t.tm_mday=bcd(r[3]&0x3f);t.tm_mon=bcd(r[5]&0x1f)-1;t.tm_year=100+bcd(r[6]);
  if(t.tm_year>=123&&t.tm_year<=199&&t.tm_mon>=0&&t.tm_mon<12&&t.tm_mday>0&&t.tm_mday<=31&&t.tm_hour<24&&t.tm_min<60&&t.tm_sec<60){time_t a=utcFromTm(t);if(a>=1700000000){rtcEpoch=a;rtcAt=now;}}
 }
 time_t cur=time(nullptr);if(cur>=1700000000&&confirmedNtp()&&rtcSaved!=ntpGeneration()){
  tm t{};gmtime_r(&cur,&t);uint8_t vals[]={makeBcd(t.tm_sec),makeBcd(t.tm_min),makeBcd(t.tm_hour),makeBcd(t.tm_mday),makeBcd(t.tm_wday),makeBcd(t.tm_mon+1),makeBcd(t.tm_year-100)};
  Wire.beginTransmission(0x51);Wire.write(4);Wire.write(vals,sizeof(vals));if(Wire.endTransmission()==0){rtcSaved=ntpGeneration();event(TR_RTC,TL_INFO,"RTC actualizado desde NTP");}
 }
}
int localBattery(){return W4BPower::status().percent;}bool localUsb(){auto p=W4BPower::status();return p.fresh&&p.raw.usb;}
bool localRtcValid(){return rtcEpoch.load()>=1700000000;}
time_t localRtcTime(){return localRtcValid()?time_t(rtcEpoch.load())+(millis()-rtcAt.load())/1000:0;}
void beginLocalHardware(Arduino_XCA9554SWSPI *io){
 expander=io;expander->pinMode(3,OUTPUT);expander->digitalWrite(3,LOW);
 // Never drive EXIO4; optional button is active-low input, no pullup through expander.
 expander->pinMode(4,INPUT);
 Preferences p;if(p.begin("mmdvm",true)){neutralX=p.getFloat("w4b_imu_x",999);neutralY=p.getFloat("w4b_imu_y",999);storedNeutral=isfinite(neutralX)&&isfinite(neutralY)&&fabsf(neutralX)<=90&&fabsf(neutralY)<=90;p.end();}W4BPower::begin();pollAux();
 if(time(nullptr)<1700000000&&localRtcValid()){struct timeval tv={localRtcTime(),0};if(settimeofday(&tv,nullptr)==0)event(TR_RTC,TL_INFO,"Hora restaurada desde RTC");}
}
bool audioReady(){return audioOK.load();}
void requestAudioTest(){testAudio.store(true);}
bool audioPending(){return queuedAudio.load()||testAudio.load();}
const char* audioStatus(){switch(audioReason.load()){case 1:return "RAM / DMA insuficiente";case 2:return "Esperando recurso";case 3:return "Codec / I2C error";case 4:return "I2S error";case 5:return "I2S inicializado";case 6:return "Escritura I2S error";case 7:return "Silencio nocturno";case 8:return "Habilitar servicio Audio";case 9:return "Muestras enviadas por I2S";default:return "Sin intento";}}
bool imuReady(){return imuOK.load();}
void notify(Cue cue){
 bool incoming=cue==Cue::CALL||cue==Cue::END||cue==Cue::FAVORITE;bool message=cue==Cue::MESSAGE;auto s=settings();
 if(W4BTerminal::ownsAudio()||W4BTerminal::txFocus())return;
 if(nightNow()){audioReason.store(7);return;}
 if(runtimePaused(SOUND)||(incoming?(!s.sound||!s.chime):(!s.sound||(!message&&!(cue==Cue::LINK?flag(LINK_TONE):flag(TOUCH_TONE)))||radioBusy()))||W4BOta::state()!=W4BOta::Idle)return;
 callCue.store(incoming||message);lastAudioTouch=pendingAt=millis();pendingCue=int(cue);queuedAudio.store(true);
}
Tilt tiltRate(){return tilt;}
void serviceLocalHardware(){
 Settings s=settings();if(testAudio.exchange(false)){if(s.sound&&!radioBusy()&&W4BOta::state()==W4BOta::Idle){pendingCue=int(Cue::FAVORITE);pendingAt=lastAudioTouch=millis();callCue.store(true);queuedAudio.store(true);}else audioReason.store(!s.sound?8:2);}
 if(!radioBusy()&&W4BOta::state()==W4BOta::Idle)pollAux();volumeIndex.store(s.volume);speak.store(s.voice);
 uint32_t now=millis();bool special=callCue.load()&&s.sound;bool suspend=W4BTerminal::ownsAudio()||W4BTerminal::txFocus()||runtimePaused(SOUND)||(!special&&(!wanted(SOUND)||radioBusy()))||!s.sound||W4BOta::state()!=W4BOta::Idle;
 if(suspend||now-pendingAt>5000){pendingCue=-1;queuedAudio.store(false);}
 bool expired=now-lastAudioTouch>1800&&!audioPlaying.load()&&pendingCue<0;
 if(audioQueue&&!stopAudio.load()&&(suspend||expired||!resources(11000,3000))){
  playingEnabled.store(false);setState(SOUND,STOPPING);expander->digitalWrite(3,LOW);stopAudio.store(true);uint8_t e=0;xQueueOverwrite(audioQueue,&e);
 }
 if(audioQueue&&audioExited.load()){
  vQueueDelete(audioQueue);audioQueue=nullptr;closeAudio();audioOK.store(false);releaseTransient(SOUND);
  setState(SOUND,s.sound?SUSPENDED:OFF);
  addLogMessage("[W4B Desktop] Audio al reposo, DMA y cola liberados");
 }
 // Short I2S session only on a touch event. Never hold audio DMA during weather/TLS.
 if(s.sound&&!audioQueue&&!suspend&&pendingCue>=0){
  if(!special&&!activationAllowed()){setState(SOUND,WAITING);}
  else if(!resources(16000,5000,1024)){audioReason.store(1);setState(SOUND,LOW_MEMORY);}
  else if((!lastAudioAttempt||now-lastAudioAttempt>5000)&&claimTransient(SOUND)){
   lastAudioAttempt=now;audioOK.store(initAudio());
   if(audioOK.load()){expander->digitalWrite(3,HIGH);playingEnabled.store(true);setState(SOUND,RUNNING);event(TR_AUDIO,TL_INFO,"Audio inicializado");lastAudioAttempt=0;}
   else {releaseTransient(SOUND);setState(SOUND,UNAVAILABLE);pendingCue=-1;queuedAudio.store(false);event(TR_AUDIO,TL_WARN,audioStatus());}
  }
 }
 if(audioQueue&&playingEnabled.load()&&!audioPlaying.load()&&!stopAudio.load()){
  int target=W4BAudioGain::codec(s.volume);
  if(codecApplied!=target){
   es8311_handle_t h=es8311_create(0,ES8311_ADDRRES_0);
   bool ok=h&&es8311_voice_volume_set(h,target,nullptr)==ESP_OK;
   if(h)es8311_delete(h);
   codecApplied=target;if(!ok)audioReason.store(3);
  }
 }
 if(audioQueue&&playingEnabled.load()&&pendingCue>=0){uint8_t e=uint8_t(pendingCue);xQueueOverwrite(audioQueue,&e);pendingCue=-1;queuedAudio.store(false);lastAudioTouch=now;}
 else if(!audioQueue&&pendingCue>=0&&state(SOUND)!=LOW_MEMORY){audioReason.store(2);setState(SOUND,WAITING);}
 else if(!audioQueue&&pendingCue<0&&s.sound&&state(SOUND)!=LOW_MEMORY&&state(SOUND)!=UNAVAILABLE)setState(SOUND,SUSPENDED);
 serviceTerminal();
 // Report a completed local call only from the idle UI service, never block the radio core on a logger lock.
 if(!radioBusy()&&W4BOta::state()==W4BOta::Idle){
  static uint32_t logged=0;auto d=ysfLocalStats();
  if(d.calls!=logged&&!d.active&&d.reason){
   logged=d.calls;char line[150];snprintf(line,sizeof line,"[W4B YSF TX] %s %s refl=%lu UDP=%lu/%lu voz=%lu pad=%lu err=%lu late=%lu ms end=%lu",
    d.wide?"VW":"DN",d.legacy?"legacy":"direct",(unsigned long)d.reflector,(unsigned long)d.sent,(unsigned long)d.attempts,(unsigned long)d.voice,(unsigned long)d.padded,(unsigned long)d.failed,(unsigned long)d.lateMax,(unsigned long)d.reason);
   addLogMessage(line);
  }
 }
 if(takeCalibration())calPending=true;
 bool useImu=wanted(IMU)&&W4BOta::state()==W4BOta::Idle;
 if(useImu&&!imuEnabled&&!imuTried&&activationAllowed()){
  imuTried=true;uint8_t who=0;
  for(uint8_t a:{uint8_t(0x6B),uint8_t(0x6A)})if(readRegs(a,0,&who,1)&&who==0x05){imuAddress=a;break;}
  bool ok=imuAddress&&writeReg(imuAddress,0x08,0)&&writeReg(imuAddress,0x02,0x40)&&writeReg(imuAddress,0x03,0x16)&&writeReg(imuAddress,0x08,0x01);
  imuEnabled=ok;imuOK.store(ok);calibrated=storedNeutral&&!calPending;fx=neutralX;fy=neutralY;setState(IMU,ok?RUNNING:UNAVAILABLE);
 }else if(!useImu){if(imuEnabled)writeReg(imuAddress,0x08,0);imuEnabled=false;imuTried=false;calibrated=false;imuOK.store(false);if(s.imu)setState(IMU,SUSPENDED);}
 if(calPending)calibrated=false;
 if(!imuEnabled){tilt={false,0,0};return;}
 now=millis();if(now-lastImu<65)return;lastImu=now;
 uint8_t b[6];if(!readRegs(imuAddress,0x35,b,6)){tilt={false,0,0};return;}
 auto val=[&](int n){return float(int16_t(uint16_t(b[n])|(uint16_t(b[n+1])<<8)))/8192.f;};
 float x=val(0),y=val(2),z=val(4),norm=sqrtf(x*x+y*y+z*z);
 if(norm<0.5f||norm>1.5f){tilt={true,0,0};return;}
 float a=atan2f(x,sqrtf(y*y+z*z))*57.29578f,beta=atan2f(y,sqrtf(x*x+z*z))*57.29578f;
 if(!calibrated){neutralX=fx=a;neutralY=fy=beta;calibrated=true;
  if(calPending&&!radioBusy()){Preferences p;if(p.begin("mmdvm",false)){bool ok=p.putFloat("w4b_imu_x",a)==4&&p.putFloat("w4b_imu_y",beta)==4;p.end();storedNeutral=ok;calPending=false;}}}
 fx+=.22f*(a-fx);fy+=.22f*(beta-fy);
 tilt={true,rate(fx-neutralX)*(s.invertX?-1:1),rate(fy-neutralY)*(s.invertY?-1:1)};
}
}
