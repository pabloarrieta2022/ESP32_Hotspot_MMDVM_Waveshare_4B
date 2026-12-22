#include "src/display/waveshare_globe.h"
#include "src/display/w4b_ar_atlas.h"
#include <cstdio>
#include <ctime>
using namespace W4BGlobe;
int main(int argc,char**argv){
 if(argc!=2)return 1;
 Globe g;g.setStyle(SOLAR_STYLE);if(!g.begin())return 2;
 uint32_t tick=100;
 tm utc{};utc.tm_year=126;utc.tm_mon=11;utc.tm_mday=20;utc.tm_hour=16;time_t day=timegm(&utc);
 auto write=[&](const char*name){
  auto pix=g.draw(0x0846);if(!pix)return false;char path[1024];snprintf(path,sizeof(path),"%s/%s.rgb565",argv[1],name);auto f=fopen(path,"wb");if(!f)return false;
  size_t n=g.solarMap()?SOLAR_W*SOLAR_H:DIAMETER*DIAMETER;auto count=fwrite(pix,sizeof(uint16_t),n,f);fclose(f);return count==n;
 };
 g.setSolar(day,true);g.focus(-35,-65,"AR",true,true);g.update(tick+=200);if(!write("global"))return 3;
 g.focusProvince(provinceByCallsign("LU5FB"));for(int i=0;i<90;++i)g.update(tick+=200);if(!write("santa_fe_day"))return 4;
 g.setSolar(day+43200,true);g.update(tick+=200);if(!write("santa_fe_night"))return 5;
 g.setSolar(day,true);g.setStyle(0);g.update(tick+=200);if(!write("orbital"))return 6;
 g.setStyle(1);g.update(tick+=200);if(!write("atlas"))return 7;
 g.setStyle(SOLAR_STYLE);g.focusProvince(provinceByCallsign("LW1MXX"));for(int i=0;i<90;++i)g.update(tick+=200);if(!write("mendoza"))return 8;
 return 0;
}
