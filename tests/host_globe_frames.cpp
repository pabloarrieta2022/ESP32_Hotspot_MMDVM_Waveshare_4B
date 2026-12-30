// Offline preview for the real C++ globe engine, not a screenshot of a device.
#include "src/display/waveshare_globe.h"
#include <cstdio>
int main(){
  W4BGlobe::Globe g;if(!g.begin())return 1;
  uint32_t now=1000;
  const float lat[]={-33.5f,51.f,36.1f},lon[]={-64.2f,9.7f,138.4f};
  const char* codes[]={"AR","DE","JP"};
  for(int j=0;j<3;j++){
    g.focus(lat[j],lon[j],codes[j]);
    for(int i=0;i<18;i++){g.update(now+=180);
      auto *pixels=g.draw(0x0884);if(!pixels)return 2;
      if(fwrite(pixels,sizeof(uint16_t),W4BGlobe::DIAMETER*W4BGlobe::DIAMETER,stdout)!=W4BGlobe::DIAMETER*W4BGlobe::DIAMETER)return 3;}
  }
}
