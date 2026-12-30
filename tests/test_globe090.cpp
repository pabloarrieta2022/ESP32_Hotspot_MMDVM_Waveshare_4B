#include "src/display/waveshare_globe.h"
#include "src/display/w4b_geo_policy.h"
#include "src/display/flags_data.h"
#include <cassert>
#include <cstdio>
#include <cstdint>
using namespace W4BGlobe;
using namespace W4BUI;
int main(){
 assert(globeTap(240,209)==TAP_HOME);
 assert(globeTap(105,209)==TAP_LEFT&&globeTap(375,209)==TAP_RIGHT);
 assert(globeTap(240,65)==TAP_UP&&globeTap(240,350)==TAP_DOWN);
 assert(globeTap(0,0)==TAP_NONE&&globeTap(80,49)==TAP_NONE&&globeTap(240,400)==TAP_NONE);
 Globe g;assert(g.begin());uint32_t t=100;
 auto hash=[&](){auto p=g.draw(0x0884);assert(p);uint64_t h=1469598103934665603ULL;for(int j=0;j<DIAMETER*DIAMETER;j++)h=(h^p[j])*1099511628211ULL;return h;};
 auto settle=[&](){for(int i=0;i<70;i++)g.update(t+=200);assert(!g.transitioning());};
 g.focus(-35,-65,"AR",true,false);g.update(t);auto home=hash();
 g.pan(0,35);assert(g.transitioning());settle();auto east=hash();assert(east!=home&&!g.spinning());
 g.pan(25,0);settle();assert(hash()!=east);
 g.pan(-25,-35);settle();assert(hash()==home);
 // repeated taps while transition in progress accumulate on the target
 g.pan(0,35);g.pan(0,35);settle();auto east2=hash();assert(east2!=east&&east2!=home);
 g.focus(-35,-65,"AR",true,false);g.update(t+=200);assert(hash()==home);
 for(const auto& f:FLAG_INDEX){assert(f.length%3==0&&f.offset+f.length<=sizeof(FLAG_DATA));unsigned total=0;for(unsigned i=f.offset;i<f.offset+f.length;i+=3){assert(FLAG_DATA[i]>0);total+=FLAG_DATA[i];}assert(total==FLAG_W*FLAG_H);}
 printf("PASS: globe touch zones, camera pan/return, %zu local RLE flag records validated\n",sizeof(FLAG_INDEX)/sizeof(FLAG_INDEX[0]));
}
