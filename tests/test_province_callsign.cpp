#include "src/display/waveshare_globe.h"
#include "src/display/w4b_ar_atlas.h"
#include <cassert>
#include <cstdio>
#include <ctime>
#include <initializer_list>
using namespace W4BGlobe;
struct Example {const char* call;const char* code;};
static const Example examples[]={
 {"LU1JXX","AR-E"},{"LW1OXX","AR-A"},{"LU1TXX","AR-Y"},{"LU1GPX","AR-P"},
 {"LW1IXX","AR-N"},{"LU1GOX","AR-H"},{"LU1LXX","AR-W"},{"LU1RXX","AR-K"},
 {"LW1SXX","AR-F"},{"LU1PXX","AR-J"},{"LW1MXX","AR-M"},{"LU1YXX","AR-Q"},
 {"LU1WXX","AR-U"},{"LU1VXX","AR-R"},{"LU1XOX","AR-Z"},{"LU1XPX","AR-V"},
 {"LU1DXX","AR-B"},{"LU1AXX","AR-C"},{"LU5FB","AR-S"},{"LW1KXX","AR-T"},
 {"LU1NXX","AR-G"},{"LU1QXX","AR-D"},{"LU1UXX","AR-L"},{"LU1HXX","AR-X"}
};
static void settle(Globe& g,uint32_t& t){for(int i=0;i<90;++i)g.update(t+=200);assert(!g.transitioning());}
static unsigned brightness(uint16_t c){return (c>>11)+((c>>5)&63)+(c&31);}
int main(){
 for(auto&e:examples)assert(provinceByCallsign(e.call)==provinceByState(e.code));
 assert(provinceByCallsign(" lu5fb/p  ")==provinceByState("Santa Fe"));
 for(auto cs:{"LW1GA","LU1GO","LU1GAA","LW1GOZ"})assert(provinceByCallsign(cs)==provinceByState("Chaco"));
 for(auto cs:{"LW1GP","LU1GZ","LU1GPA","LW1GZZ"})assert(provinceByCallsign(cs)==provinceByState("Formosa"));
 assert(provinceByCallsign("LU1XA")==provinceByState("Santa Cruz"));
 assert(provinceByCallsign("LW1XZ")==provinceByState("Tierra del Fuego"));
 for(auto cs:{"LU1BA","LU1CA"})assert(provinceByCallsign(cs)==provinceByState("CABA"));
 assert(provinceByCallsign("LW1EA")==provinceByState("Buenos Aires"));
 for(auto cs:{"","LU","LU5","LU5F","LU0DEMO","LU1FFFF","LU1F1","LU11FA","LU1ZAA","AZ1FA","EA1FA","7221234","LU1FA/EA","LU1FA /P","LU1FA/","LU1FA-2","LU1FA\n","LU1FÁ"})assert(!provinceByCallsign(cs));
 assert(!provinceByCallsign(nullptr));
 assert(provinceFromLocation("Cordoba","Rosario","LU5FB")==provinceByState("Cordoba"));
 assert(provinceFromLocation("","Cordoba","LU5FB")==provinceByState("Santa Fe"));
 assert(provinceFromLocation("","Rosario","7221234")==provinceByState("Santa Fe"));
 assert(!provinceFromLocation("","","7221234"));
 Globe g;assert(g.begin());uint32_t t=100;
 tm utc{};utc.tm_year=126;utc.tm_mon=2;utc.tm_mday=20;utc.tm_hour=15;time_t day=timegm(&utc);
 for(uint8_t style=0;style<=SOLAR_STYLE;style++){
  g.setStyle(style);g.setSolar(day,true);
  for(auto&e:examples){
   auto p=provinceByCallsign(e.call);
   g.focus(-35,-65,"AR",true,false);g.focusProvince(p);settle(g,t);
   assert(g.zoomLevel()>3.f);
   if(style==SOLAR_STYLE)assert(g.solarZoomLevel()>10.f&&!g.scratchReady());
   auto canvas=g.draw(0);
   if(!canvas||g.visibleCountryPixels()==0){fprintf(stderr,"FAIL style %u %s %s\n",style,e.call,e.code);return 1;}
   if(style==SOLAR_STYLE)assert(!g.scratchReady());
  }
  printf("PASS: style %u, all 24 jurisdictions rendered\n",style);
 }
 auto p=provinceByCallsign("LU5FB");g.focusProvince(p);settle(g,t);
 g.setSolar(day,true);auto image=g.draw(0);unsigned long lit=0,dark=0;for(int i=0;i<SOLAR_W*SOLAR_H;i++)lit+=brightness(image[i]);
 g.setSolar(day+43200,true);image=g.draw(0);for(int i=0;i<SOLAR_W*SOLAR_H;i++)dark+=brightness(image[i]);assert(lit>dark);
 g.setSolar(0,true);assert(!g.solarValid()&&g.draw(0));
 // Switching styles midfocus never loses the inferred province.
 g.setStyle(0);assert(g.draw(0)&&g.visibleCountryPixels()>0);
 g.setStyle(SOLAR_STYLE);assert(g.draw(0)&&g.visibleCountryPixels()>0&&!g.scratchReady());
 g.focus(-35,-65,"AR",false,false);settle(g,t);assert(g.solarZoomLevel()==1.f&&g.zoomLevel()==1.f);assert(g.draw(0)&&!g.scratchReady());
 g.focusProvince(p);settle(g,t);g.pan(0,20);settle(g,t);assert(g.solarZoomLevel()==1.f&&g.zoomLevel()==1.f);
 puts("PASS: callsign validation, priority, UTC day/night, 168 views, style switching, home and pan");
}
