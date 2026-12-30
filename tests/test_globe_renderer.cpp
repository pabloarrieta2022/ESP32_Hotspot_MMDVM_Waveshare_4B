#include "src/display/waveshare_globe.h"
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <initializer_list>
int main(){
  W4BGlobe::Globe g;
  assert(g.begin());assert(g.ready());
  struct Country{float lat,lon;const char* iso;};
  uint32_t now=100;
  for(auto c:{Country{-33.5f,-64.2f,"AR"},{40.1f,-3.5f,"ES"},{51.f,9.7f,"DE"},{36.1f,138.4f,"JP"},{-10,-52,"BR"},{39.5f,-97.5f,"US"}}) {
    g.focus(c.lat,c.lon,c.iso);
    for(int j=0;j<25;j++)g.update(now+=200);
    assert(g.focused()&&!g.spinning());
    auto *bitmap=g.draw(0x0884);assert(bitmap);
    auto count=g.visibleCountryPixels();
    printf("%s: %u highlighted samples; centered marker %04x\n",c.iso,count,bitmap[(W4BGlobe::DIAMETER/2)*W4BGlobe::DIAMETER+W4BGlobe::DIAMETER/2]);
    assert(count>12);assert(bitmap[(W4BGlobe::DIAMETER/2)*W4BGlobe::DIAMETER+W4BGlobe::DIAMETER/2]==0xFFFB);
  }
  g.focus(41.9,12.45,"VA");for(int j=0;j<25;j++)g.update(now+=200);
  auto *bitmap=g.draw(0x0884);assert(bitmap&&bitmap[(W4BGlobe::DIAMETER/2)*W4BGlobe::DIAMETER+W4BGlobe::DIAMETER/2]==0xFFFB);
  g.end();assert(!g.ready()&&!g.draw(0));assert(g.begin());g.clearFocus();assert(g.spinning()&&!g.focused());g.update(now+=200);assert(g.draw(0x0884));
}
