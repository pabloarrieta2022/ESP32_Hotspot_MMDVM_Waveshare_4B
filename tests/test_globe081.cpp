#include "src/display/waveshare_globe.h"
#include "src/display/w4b_geo_policy.h"
#include "src/display/w4b_ar_atlas.h"
#include <cassert>
#include <cstdio>
#include <set>
using namespace W4BGlobe;
using namespace W4BUI;
int main(){
 auto a=cameraDecision(MOTION_SMART,false,false,false);assert(a.home&&!a.spin);
 a=cameraDecision(MOTION_SMART,true,false,false);assert(!a.home&&!a.spin);
 a=cameraDecision(MOTION_CONTINUOUS,false,false,false);assert(!a.home&&a.spin);
 a=cameraDecision(MOTION_CONTINUOUS,true,false,false);assert(!a.home&&!a.spin);
 a=cameraDecision(MOTION_STATIC,true,false,false);assert(a.home&&!a.spin);
 a=cameraDecision(MOTION_STATIC,false,true,false);assert(a.spin&&!a.home);
 a=cameraDecision(MOTION_CONTINUOUS,false,false,true);assert(a.home&&!a.spin);
 Globe g;assert(g.begin());g.focus(-33.5f,-64.2f,"AR",true,false);uint32_t t=100;assert(g.update(t));assert(g.draw(0x0884));assert(!g.update(t+=200));assert(g.visibleCountryPixels()==0);
 g.focus(-33.5f,-64.2f,"AR",false,false);assert(!g.update(t+=200));assert(!g.transitioning());
 g.releaseScratch();assert(g.ready()&&!g.scratchReady());assert(g.draw(0x0884)&&g.scratchReady());
 g.focus(-33.5f,-64.2f,"AR",true,true);std::set<uint64_t> hashes;
 for(int i=0;i<6;i++){g.setStyle(i);g.update(t+=200);auto p=g.draw(0x0884);assert(p&&g.visibleCountryPixels()>90);uint64_t h=1469598103934665603ULL;for(int j=0;j<DIAMETER*DIAMETER;j++)h=(h^p[j])*1099511628211ULL;assert(hashes.insert(h).second);}
 g.setStyle(0);g.focus(36,138,"JP");assert(g.transitioning());for(int i=0;i<70;i++)g.update(t+=200);assert(!g.transitioning());assert(g.draw(0x0884)&&g.visibleCountryPixels()>0);
 g.focus(-33.5f,-64.2f,"AR",false,false);for(int i=0;i<70;i++)g.update(t+=200);assert(!g.transitioning()&&g.draw(0x0884)&&g.visibleCountryPixels()==0);
 g.focusProvince(provinceByState("Santa Fe"));for(int i=0;i<80;i++)g.update(t+=200);assert(g.zoomLevel()>3&&g.draw(0x0884)&&g.visibleCountryPixels()>0);g.focus(-33.5f,-64.2f,"AR",false,false);for(int i=0;i<80;i++)g.update(t+=200);assert(g.zoomLevel()<1.01f&&g.draw(0x0884)&&g.visibleCountryPixels()==0);
 puts("PASS: six distinct map themes, smart/static/continuous/manual decisions, idle home, same-country no redraw, scratch lifecycle and optional provincial return");
}
