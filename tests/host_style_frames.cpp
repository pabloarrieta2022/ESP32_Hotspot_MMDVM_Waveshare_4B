#include "src/display/waveshare_globe.h"
#include <cstdio>
#include <cstdlib>
using namespace W4BGlobe;
int main(int argc,char** argv){
 if(argc!=2)return 1;Globe g;if(!g.begin())return 2;g.focus(-33.5f,-64.2f,"AR",true,true);g.setSolar(1797602400,true);
 for(int i=0;i<6;i++){g.setStyle(i);g.update(1000+i*200);auto p=g.draw(0x0884);if(!p)return 3;char path[1024];snprintf(path,sizeof(path),"%s/style%d.rgb565",argv[1],i);auto f=fopen(path,"wb");if(!f)return 4;fwrite(p,sizeof(uint16_t),DIAMETER*DIAMETER,f);fclose(f);}return 0;
}
