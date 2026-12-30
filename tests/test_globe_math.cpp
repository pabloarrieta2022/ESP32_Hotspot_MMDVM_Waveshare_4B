#include "src/display/globe_math.h"
#include <cassert>
#include <cmath>
#include <initializer_list>
int main() {
  using namespace W4BGlobe;
  assert(std::abs(shortestDelta(179,-179)-2)<0.001f);
  assert(std::abs(shortestDelta(-179,179)+2)<0.001f);
  for(auto lat:{-80.f,-33.5f,0.f,40.1f,80.f}) {
    auto p=project(lat,-64.2f,lat,-64.2f);
    assert(std::abs(p.x)<0.0001f && std::abs(p.y)<0.0001f && p.z>0.999f);
  }
  assert(project(0,180,0,0).z<0);
  assert(project(0,90,0,0).x>0.999f);
}
