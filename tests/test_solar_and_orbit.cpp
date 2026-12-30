#include "src/display/globe_math.h"
#include "src/display/waveshare_globe.h"
#include <cstdio>
#include <cassert>
#include <cmath>
#include <ctime>
#include <initializer_list>
using namespace W4BGlobe;
int main(){
 auto equinox=solarAt(79,720);assert(fabsf(equinox.lat)<2);assert(fabsf(equinox.lon)<4);
 auto june=solarAt(171,720);assert(june.lat>22&&june.lat<25);
 auto dec=solarAt(355,720);assert(dec.lat< -22&&dec.lat> -25);
 auto sun=solarAt(79,0);assert(fabsf(sun.lon)>175);
 for(float x:{0.f,0.5f,0.95f}){
  Point p=perspective(x,0,sqrtf(1-x*x));assert(fabsf(p.x*p.x+p.z*p.z-1)<.0001f);
  Point q=perspectiveProject(p);assert(fabsf(q.x-x)<.001f);
 }
 Globe g;assert(g.begin());g.setTheme(true);g.focus(-33.5,-64.2,"AR");
 uint32_t now=10;for(int i=0;i<40;i++)g.update(now+=200);
 // 2026-12-18 16:00 UTC vs 04:00 UTC, Rosario in daylight vs night.
 struct tm tm{};tm.tm_year=126;tm.tm_mon=11;tm.tm_mday=18;tm.tm_hour=16;
 time_t noon=timegm(&tm);g.setSolar(noon,true);g.update(now+=200);auto pix=g.draw(0x0884);
 assert(pix&&g.visibleCountryPixels()>90);assert(pix[(W4BGlobe::DIAMETER/2)*W4BGlobe::DIAMETER+W4BGlobe::DIAMETER/2]==0xFFFB);
 auto day=pix[(140*W4BGlobe::DIAMETER/320)*W4BGlobe::DIAMETER+(90*W4BGlobe::DIAMETER/320)];g.setSolar(noon-43200,true);g.update(now+=200);pix=g.draw(0x0884);auto night=pix[(140*W4BGlobe::DIAMETER/320)*W4BGlobe::DIAMETER+(90*W4BGlobe::DIAMETER/320)];assert(day!=night);
 g.spin(true);g.setTilt(true,30,-15);assert(g.update(now+=200));assert(g.draw(0x0884));
 printf("Solar equinox/solstices, perspective, highlighted country, day/night and tilt PASS\n");
}
