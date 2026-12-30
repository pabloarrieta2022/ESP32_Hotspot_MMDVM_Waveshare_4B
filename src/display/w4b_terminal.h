#pragma once
#include <Arduino.h>
#include "src/display/w4b_terminal_wire.h"
#include "src/display/w4b_agc.h"
namespace W4BTerminal {
struct Status {bool enabled,monitor,txAllowed,ready,held,hardware,micOK,onAir; uint8_t codec,rxCaps,txCaps; uint32_t session,played,captured,drops;uint8_t gain;bool wide;uint8_t error;uint32_t codecUs;bool agc;uint8_t txStage;uint32_t txHeap,txLargest,txStack;};
struct Meter {bool active,tx,limited;uint16_t inputRms,inputPeak,outputRms,outputPeak,gainQ8;uint32_t inputClips;};
Meter meter();
struct Interop {bool legacy=false,txAgc=true;uint8_t dgid=0,mic=0;}; // 0 auto, 1 ADC1, 2 ADC2
Interop interop();
bool setInterop(Interop);
bool draining();
bool drainPermitted(unsigned codec,uint32_t session);
unsigned drainCount(unsigned codec,uint32_t session);
bool drainEncoded(unsigned codec,uint32_t session,Enc&);
void finishDrain(uint32_t session);
bool agcEnabled();
bool setAgc(bool enabled);
void reportMeter(const W4BAgc::Result&,bool tx);
void clearMeter();
void begin();
Status status();
bool configure(bool enabled,bool monitor,bool txAllowed); // persist; TX defaults off
bool disableRuntime(); // all optional services off / factory reset
// The LCD focus stops optional allocations without changing persisted services.
void setFocus(bool active);
bool txFocus();
// Local microphone diagnostic blocks all network TX/RX audio until its buffer is released.
void setLocalTest(bool active);
bool localTest();
bool prepareTx(); // worker allocates/initializes encoder before micOK/any network voice
void txCheckpoint(uint8_t stage,uint32_t free=0,uint32_t largest=0,uint32_t stack=0);
const char* errorText(uint8_t error);
void press(bool down); // LCD only, must be refreshed while held
void cancel(); // release immediately, require new physical press
void poll(); // LCD task
bool needHardware(); bool ownsAudio(); bool recording(); bool playback(Pcm&);
void hardware(bool ready,bool mic);
void onAir(bool active);
void capture(const Pcm&); void played();
bool encoded(unsigned codec,Enc&); unsigned encodedCount(unsigned codec);
bool txPermitted(unsigned codec); // guarded by explicit physical hold/OTA
bool audioOptions(unsigned gain,bool wide);
bool wantsVoice();
void voice(unsigned codec,const uint8_t*data,unsigned len);
void audioFault(uint8_t code);
void closeAudioWorker(); // after I2S worker exits
}
