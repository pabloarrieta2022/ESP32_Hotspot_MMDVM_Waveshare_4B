#pragma once
#include <Arduino.h>
class Arduino_XCA9554SWSPI;
namespace W4BUI {
enum class Cue:uint8_t {CLICK,RADIO,WORLD,NETWORK,SYSTEM,OPTIONS,CLOCK,CITY,FOCUS,DEMO,ON,OFF,START,CALL,END,FAVORITE,LINK,MESSAGE,COUNT};
void beginLocalHardware(Arduino_XCA9554SWSPI *io);
void serviceLocalHardware(); // only LCD task: all I2C transactions serialized with touch
bool audioQuiescentForOta();
// Volatile local 2-second mic test, no RF/network output or storage.
enum class MicTestKind:uint8_t {PCM16,PCM8};
bool requestMicTest(MicTestKind kind=MicTestKind::PCM8);
MicTestKind micTestKind();
void cancelMicTest();
uint8_t micTestState(); // 0 idle, 1 record, 2 play, 3 complete, 4 canceled/error
struct MicStats {uint16_t leftRms,rightRms,leftPeak,rightPeak,clips;uint8_t channel;uint32_t frames;};
MicStats micStats();
void notify(Cue cue);
bool audioReady();
void requestAudioTest();
bool audioPending();
const char* audioStatus();
int localBattery();
bool localUsb();
time_t localRtcTime();
bool localRtcValid();
bool imuReady();
struct Tilt {bool valid;float lon,lat;};
Tilt tiltRate();
}
