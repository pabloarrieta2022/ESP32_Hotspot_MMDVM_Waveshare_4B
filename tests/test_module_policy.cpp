#include "src/display/w4b_module_policy.h"
#include "src/display/w4b_relay_policy.h"
#include <cassert>
#include <cstring>
using namespace W4BUI;
int main(){
 Settings s{};assert(s.globe&&s.solar&&s.idle&&s.weather);assert(idleSeconds[s.delayIndex]==600);
 assert(wants(GLOBE,s,VIEW_WORLD)&&wants(WEATHER,s,VIEW_WORLD));
 assert(!wants(GLOBE,s,VIEW_CLOCK)&&wants(WEATHER,s,VIEW_CLOCK)&&wants(CLOCK,s,VIEW_CLOCK));
 assert(!wants(GLOBE,s,VIEW_MENU)&&wants(WEATHER,s,VIEW_MENU));
 assert(!wants(GLOBE,s,VIEW_OTA)&&!wants(WEATHER,s,VIEW_OTA));
 assert(!idleDue(s,VIEW_WORLD,false,599999)&&idleDue(s,VIEW_WORLD,false,600000));
 assert(!idleDue(s,VIEW_WORLD,true,999999)&&!idleDue(s,VIEW_MENU,false,999999));
 s.city=4;s.voice=true;
 applyModule(s,CLOCK,false);assert(!s.weather&&!s.idle);applyModule(s,WEATHER,true);assert(s.idle&&s.weather);
 applyModule(s,IMU,true);assert(s.imu&&s.globe&&wants(IMU,s,VIEW_WORLD)&&!wants(IMU,s,VIEW_MENU));
 applyModule(s,GLOBE,false);assert(!s.globe&&!s.solar&&!s.imu);
 for(unsigned i=0;i<COUNT_MODULES;i++)applyModule(s,Module(i),true);
 allOff(s);assert(!anyEnabled(s)&&s.city==4&&s.voice);
 char out[32];assert(normalizeRelay("192.168.1.10",out,sizeof(out))&&!strcmp(out,"192.168.1.10:8088"));
 assert(normalizeRelay("10.0.0.22:8888",out,sizeof(out)));assert(normalizeRelay("",out,sizeof(out))&&!out[0]);
 assert(!normalizeRelay("8.8.8.8",out,sizeof(out)));assert(!normalizeRelay("127.0.0.1",out,sizeof(out)));
 assert(!normalizeRelay("http://192.168.1.10",out,sizeof(out)));assert(!normalizeRelay("192.168.1.1:999999",out,sizeof(out)));
 assert(!normalizeRelay("192.168.1.1:8080/x",out,sizeof(out)));
}
