#include "src/display/waveshare_globe.h"
#include "src/display/globe_math.h"
#include <cassert>
#include <cstdio>
#include <ctime>
using namespace W4BGlobe;
static unsigned brightness(uint16_t c){return (c>>11)+((c>>5)&63)+(c&31);}
int main(){
 Globe g;g.setStyle(SOLAR_STYLE);assert(g.begin()&&!g.scratchReady());g.focus(0,0,"",true,false);
 tm utc{};utc.tm_year=126;utc.tm_mon=2;utc.tm_mday=20;utc.tm_hour=12;time_t noon=timegm(&utc);
 g.setSolar(noon,true);assert(g.solarValid()&&g.update(100));auto p=g.draw(0);assert(p&&!g.scratchReady());
 uint16_t day=p[(SOLAR_H/2+12)*SOLAR_W+SOLAR_W/2];uint16_t dark=p[(SOLAR_H/2+12)*SOLAR_W+20];
 assert(!g.update(200));g.setSolar(noon+30,true);assert(!g.update(300));g.setSolar(noon+60,true);assert(g.update(400));
 g.setSolar(noon+43200,true);assert(g.update(500));p=g.draw(0);
 assert(brightness(p[(SOLAR_H/2+12)*SOLAR_W+SOLAR_W/2])<brightness(day));
 assert(brightness(p[(SOLAR_H/2+12)*SOLAR_W+20])>brightness(dark));
 g.setSolar(0,true);assert(!g.solarValid()&&g.update(600));assert(g.draw(0));
 g.focus(-35,-65,"AR",true,true);g.setSolar(noon,true);g.update(700);assert(g.draw(0)&&g.visibleCountryPixels()>10);
 g.setStyle(0);assert(g.draw(0)&&g.scratchReady());g.setStyle(SOLAR_STYLE);assert(g.draw(0)&&!g.scratchReady());
 puts("PASS: real UTC far-side illumination, one-minute update, invalid-time fallback, highlight and reuse of globe canvas");
}
