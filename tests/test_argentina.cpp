#include "src/display/waveshare_globe.h"
#include "src/display/w4b_ar_atlas.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>
int main(){
 using namespace W4BGlobe;
 assert(provinceByState("Santa Fe")==provinceByState("AR-S"));
 assert(provinceByState("Córdoba")!=0);assert(provinceByState("CABA")!=0);
 assert(provinceFromLocation("","Rosario")==provinceByState("AR-S"));assert(provinceFromLocation("","Mar del Plata")==provinceByState("AR-B"));assert(provinceFromLocation("","Bariloche")==provinceByState("AR-R"));assert(provinceFromLocation("Santa Fe","Bariloche")==provinceByState("AR-S"));assert(provinceFromLocation("","San Martin")==0);assert(provinceByState("UNKNOWN")==0);assert(provinceByState("")==0);
 assert(sizeof(PROVINCES)/sizeof(PROVINCES[0])==25);
 Globe g;assert(g.begin());uint32_t t=100;
 for(bool satellite:{false,true}){
  g.setTheme(satellite);
  for(const char* state:{"Santa Fe","Cordoba","Mendoza","Tierra del Fuego","Buenos Aires","CABA"}){
   g.focusProvince(provinceByState(state));for(int i=0;i<50;i++)g.update(t+=200);
   auto p=g.draw(0x0884);assert(p);unsigned count=g.visibleCountryPixels();printf("%s %s: %.2f zoom, %u highlighted samples\n",satellite?"orbital":"atlas",state,g.zoomLevel(),count);assert(g.zoomLevel()>3&&count>0);
   g.clearFocus();for(int i=0;i<50;i++)g.update(t+=200);assert(g.zoomLevel()<1.05f);
  }
 }
 g.end();assert(!g.ready());puts("PASS: Argentine region focus, both themes, return to globe and PSRAM lifecycle");
}
