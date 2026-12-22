#include "src/display/waveshare_globe.h"
#include "src/display/flags_data.h"
#include <cstdio>
#include <cassert>
#include <string>
using namespace W4BGlobe;
void save(const std::string&p,const uint16_t*data,int n){FILE*f=fopen(p.c_str(),"wb");assert(f);assert(fwrite(data,2,n,f)==size_t(n));fclose(f);}
int main(int argc,char**argv){assert(argc==2);std::string dir=argv[1];Globe g;assert(g.begin());uint32_t t=100;
 g.focus(-35,-65,"AR",true,false);g.setStyle(0);g.update(t);save(dir+"/home.rgb565",g.draw(0x0884),DIAMETER*DIAMETER);
 g.focus(36,138,"JP",true,true);g.setStyle(1);g.update(t+=200);save(dir+"/japan.rgb565",g.draw(0x0884),DIAMETER*DIAMETER);
 for(const auto&f:FLAG_INDEX){if(std::string(f.iso)!="AR"&&std::string(f.iso)!="JP")continue;uint16_t data[FLAG_W*FLAG_H];int pos=0;for(uint32_t i=f.offset;i<f.offset+f.length;i+=3)for(int k=0;k<FLAG_DATA[i];k++){assert(pos<FLAG_W*FLAG_H);data[pos++]=FLAG_DATA[i+1]|(uint16_t(FLAG_DATA[i+2])<<8);}assert(pos==FLAG_W*FLAG_H);save(dir+"/"+f.iso+".rgb565",data,pos);}
}
