// Preview two exact C++ globe frames in daylight and darkness (not device capture).
#include "src/display/waveshare_globe.h"
#include <ctime>
#include <cstdio>
int main(){
 W4BGlobe::Globe g;if(!g.begin())return 1;
 g.setTheme(true);g.focus(-33.5,-64.2,"AR");
 uint32_t ms=1;for(int i=0;i<40;i++)g.update(ms+=200);
 struct tm t{};t.tm_year=126;t.tm_mon=11;t.tm_mday=18;t.tm_hour=16;
 time_t utc=timegm(&t);
 for(int i=0;i<2;i++){
  g.setSolar(utc-i*43200,true);g.update(ms+=200);
  auto p=g.draw(0x0884);
  if(!p||fwrite(p,2,W4BGlobe::DIAMETER*W4BGlobe::DIAMETER,stdout)!=W4BGlobe::DIAMETER*W4BGlobe::DIAMETER)return 2;
 }
}
