#pragma once
#include <cmath>
namespace W4BGlobe {
constexpr float PI_F=3.14159265358979323846f;
constexpr float RAD=PI_F/180.0f;
inline float wrapLongitude(float lon) {
  while(lon>=180.0f) lon-=360.0f;
  while(lon< -180.0f) lon+=360.0f;
  return lon;
}
inline float shortestDelta(float from,float to) { return wrapLongitude(to-from); }
struct Point { float x,y,z; };
inline Point project(float lat,float lon,float centerLat,float centerLon) {
  float a=lat*RAD, b=shortestDelta(centerLon,lon)*RAD, c=centerLat*RAD;
  float sl=sinf(a), cl=cosf(a), sc=sinf(c), cc=cosf(c);
  return {cl*sinf(b),cc*sl-sc*cl*cosf(b),sc*sl+cc*cl*cosf(b)};
}
}

namespace W4BGlobe {
struct Solar {float lat,lon;};
// Approximate solar declination and equation of time (NOAA fractional year).
// Inputs are UTC day of year (0-based) and UTC minutes, never a local offset.
inline Solar solarAt(int yday,float utcMinutes,int days=365) {
 float g=2*PI_F/days*(yday+(utcMinutes/60.f-12.f)/24.f);
 float eq=229.18f*(0.000075f+0.001868f*cosf(g)-0.032077f*sinf(g)-0.014615f*cosf(2*g)-0.040849f*sinf(2*g));
 float dec=0.006918f-0.399912f*cosf(g)+0.070257f*sinf(g)-0.006758f*cosf(2*g)+0.000907f*sinf(2*g)-0.002697f*cosf(3*g)+0.00148f*sinf(3*g);
 return {dec/RAD,wrapLongitude(180.f-(utcMinutes+eq)/4.f)};
}
// Sphere intersection for finite camera distance, tangent-normalized disc.
inline Point perspective(float u,float v,float orthographicZ,float distance=4.5f) {
 float k2=distance*distance-1.f;
 float t=(distance-orthographicZ)/(1.f+(1.f-orthographicZ*orthographicZ)/k2);
 float scale=t/sqrtf(k2);return {u*scale,v*scale,distance-t};
}
inline Point perspectiveProject(Point p,float distance=4.5f) {
 float f=sqrtf(distance*distance-1.f)/(distance-p.z);
 return {p.x*f,p.y*f,p.z};
}
}
