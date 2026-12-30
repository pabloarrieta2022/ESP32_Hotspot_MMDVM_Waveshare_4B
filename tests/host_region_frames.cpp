#include "src/display/waveshare_globe.h"
#include "src/display/w4b_ar_atlas.h"
#include <cstdio>
#include <ctime>
int main(){using namespace W4BGlobe;Globe g;if(!g.begin())return 1;
 uint32_t ms=100;struct tm t{};t.tm_year=126;t.tm_mon=11;t.tm_mday=18;t.tm_hour=16;time_t utc=timegm(&t);
 for(int i=0;i<3;i++){g.setTheme(i!=2);g.setSolar(utc,true);
 if(i==0)g.focus(-35,-65,"AR");else g.focusProvince(provinceByState("Santa Fe"));
 for(int k=0;k<50;k++)g.update(ms+=200);
 auto p=g.draw(0x0884);if(!p||fwrite(p,2,DIAMETER*DIAMETER,stdout)!=DIAMETER*DIAMETER)return 2;
 }return 0;}
