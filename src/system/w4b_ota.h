// Shared fail-closed application OTA for the dedicated Waveshare 4B.
#pragma once
#include <Arduino.h>
namespace W4BOta {
enum Owner : int { Idle=0, Web=1, Arduino=2, StagedWeb=3, StagedArduino=4, Rebooting=5, Confirming=6 };
bool begin(Owner owner,size_t expected,String &error,bool bufferWhole=false);
bool write(Owner owner,const uint8_t *data,size_t size,String &error);
bool finish(Owner owner,String &error);
bool activate(Owner owner,String &error);
bool cancel(Owner owner);
bool selectPrevious(String &error);
// Actual boot metadata. No OTA may overwrite the fallback while probation is pending.
struct BootStatus { const char* running; const char* boot; const char* imageState; bool allowed; bool pending; bool canConfirm; uint32_t remaining; int lastError; };
BootStatus bootStatus();
bool confirmRunning(String &error);
void validateRunningAfterBoot();
// Experimental tests are permitted only after the normal OTA probation.
bool experimentalTestReady();
struct Progress{uint8_t phase;uint32_t received,written,total,cache;bool park;};
Progress progress();
bool displayMustPark();
int state();
void loadNativeSettings();
bool storeNativeSettings(bool enabled,const String &password);
bool nativeConfigured();
}
