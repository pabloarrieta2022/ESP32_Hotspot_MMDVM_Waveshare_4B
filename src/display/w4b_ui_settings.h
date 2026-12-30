#pragma once
#include <Arduino.h>
#include "src/display/w4b_module_policy.h"
namespace W4BUI {
enum ServiceState:uint8_t {OFF,WAITING,RUNNING,READY,LOW_MEMORY,UNAVAILABLE,ERROR,STOPPING,SUSPENDED};
struct City {const char* name; float lat,lon;};
extern const City cities[];extern const uint8_t cityCount;
extern const char*const moduleNames[COUNT_MODULES];
void beginSettings();
Settings settings();
bool save(const Settings &s);
bool saveOptions(const Settings &s);
bool disableAll();
bool setModule(Module m,bool enabled);
uint32_t settingStamp();
void setState(Module m,ServiceState s);
ServiceState state(Module m);
const char* stateName(ServiceState s);
bool resources(size_t internal,size_t largest,size_t psram=0);
bool activationAllowed();
void setForeground(Foreground f);Foreground foreground();
bool wanted(Module m);
bool claimTransient(Module m);void releaseTransient(Module m);
bool radioBusy();
bool setWeatherRelay(const char* host);
void weatherRelay(char* out,size_t cap);
bool isFavoriteTg(uint32_t tg);
bool toggleFavoriteTg(uint32_t tg);
void requestCalibration();bool takeCalibration();
}
