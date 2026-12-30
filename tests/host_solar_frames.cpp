#include "src/display/waveshare_globe.h"
#include <cstdio>
#include <ctime>
using namespace W4BGlobe;
int main(int argc,char** argv){
 if(argc!=2)return 1;Globe g;g.setStyle(SOLAR_STYLE);if(!g.begin())return 2;
 g.focus(-33.5f,-64.2f,"AR",true,true);
 tm t{};t.tm_year=126;t.tm_mon=11;t.tm_mday=20;
 for(int i=0;i<2;i++){t.tm_hour=i?4:16;g.setSolar(timegm(&t),true);g.update(1000+i*200);auto p=g.draw(0);if(!p)return 3;char path[1024];snprintf(path,sizeof(path),"%s/solar%d.rgb565",argv[1],i);auto f=fopen(path,"wb");if(!f)return 4;fwrite(p,sizeof(uint16_t),SOLAR_W*SOLAR_H,f);fclose(f);}return 0;
}
