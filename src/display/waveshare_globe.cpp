#include "src/display/waveshare_globe.h"
#include "src/display/globe_math.h"
#include "src/display/globe_atlas_lite.h"
#include "src/display/w4b_ui_assets.h"
#include "src/display/w4b_region_texture.h"
#include "src/display/w4b_ar_atlas.h"
#include <esp_heap_caps.h>
#include <cstring>
#include <algorithm>

namespace W4BGlobe {
namespace {
constexpr int N=SAMPLE,D=DIAMETER;
uint16_t color(int r,int g,int b) { return uint16_t(((r&248)<<8)|((g&252)<<3)|(b>>3)); }
uint16_t shade(uint16_t c,int light) {
  return uint16_t((((c>>11)*light/255)<<11)|((((c>>5)&63)*light/255)<<5)|((c&31)*light/255));
}
const uint16_t palette[]={0x5CC9,0x7D6B,0x8D6A,0xA5EA,0x4D6D,0x7D8E,0xA60E,0x548A};
constexpr uint16_t OCEAN=0x2499, GOLD=0xFE20, OUTLINE=0xFFFB;
}
bool Globe::ensureScratch(){
 if(scratchReady())return true;
 releaseScratch();
 ids=(uint8_t*)heap_caps_malloc(N*N,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
 normals=(uint16_t*)heap_caps_malloc(N*N*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
 textureColors=(uint16_t*)heap_caps_malloc(N*N*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
 if(!scratchReady()){releaseScratch();return false;}
 for(int y=0;y<N;y++)for(int x=0;x<N;x++){
   float u=(x+.5f-N/2.f)/(N/2.f-.5f),v=(N/2.f-y-.5f)/(N/2.f-.5f),z=1-u*u-v*v;
   normals[y*N+x]=z<=0?0:uint16_t(1+sqrtf(z)*32766.f);
 }
 return true;
}
bool Globe::begin(){
 if(ready())return true;end();
 pixels=(uint16_t*)heap_caps_malloc(D*D*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
 if(!pixels)return false;
 for(int i=0;i<=1024;i++){
  asinTable[i]=uint16_t(lroundf((PI_F/2-asinf(i/512.f-1))*ATLAS_H/PI_F));
  atanTable[i]=uint16_t(lroundf(atanf(i/1024.f)*ATLAS_W/(2*PI_F)));
 }
 dirty=true;previous=0;if(!solarMap()&&!ensureScratch()){end();return false;}return true;
}
void Globe::releaseScratch(){free(ids);free(normals);free(textureColors);ids=nullptr;normals=nullptr;textureColors=nullptr;}
void Globe::end(){releaseScratch();free(pixels);pixels=nullptr;previous=0;dirty=true;}
void Globe::focus(float lat,float lon,const char* iso,bool instant,bool highlight){
 uint8_t id=0;if(iso&&*iso)for(unsigned i=1;i<sizeof(ATLAS_ISO)/sizeof(ATLAS_ISO[0]);i++)if(iso[0]==ATLAS_ISO[i][0]&&iso[1]==ATLAS_ISO[i][1]){id=i;break;}
 lat=std::max(-89.9f,std::min(89.9f,lat));lon=wrapLongitude(lon);
 if(!province&&haveFocus&&!freeSpin&&fabsf(targetLat-lat)<.01f&&fabsf(shortestDelta(targetLon,lon))<.01f&&targetId==id&&highlightTarget==highlight&&!instant)return;
 province=0;regional=false;phaseStarted=0;desiredZoom=1;desiredSolarScale=1;
 targetLat=lat;targetLon=lon;targetId=id;haveFocus=true;freeSpin=false;highlightTarget=highlight;dirty=true;
 if(instant){centerLat=lat;centerLon=lon;zoom=1;solarScale=1;}
}
bool Globe::transitioning()const{return (province&&!regional)||fabsf(zoom-desiredZoom)>.01f||(solarMap()&&fabsf(solarScale-desiredSolarScale)>.01f)||(haveFocus&&(fabsf(shortestDelta(centerLon,targetLon))>.08f||fabsf(targetLat-centerLat)>.08f));}
void Globe::focusProvince(uint8_t id){if(!id||id>=sizeof(PROVINCES)/sizeof(PROVINCES[0]))return;if(haveFocus&&province==id&&!freeSpin)return;focus(-35,-65,"AR");province=id;provinceLat=PROVINCES[id].lat;provinceLon=PROVINCES[id].lon;}
void Globe::pan(float dLat,float dLon){
 // Accumulate repeated taps on the target, not on the intermediate animation.
 float lat=(haveFocus&&!freeSpin)?targetLat:centerLat,lon=(haveFocus&&!freeSpin)?targetLon:centerLon;
 focus(std::max(-85.f,std::min(85.f,lat+dLat)),lon+dLon,nullptr,false,false);
}
void Globe::clearFocus(){if(!haveFocus&&freeSpin)return;province=0;regional=false;phaseStarted=0;desiredZoom=1;desiredSolarScale=1;haveFocus=false;targetId=0;freeSpin=true;dirty=true;}
void Globe::spin(bool value){if(freeSpin!=value){freeSpin=value;dirty=true;}}
void Globe::setStyle(uint8_t value){if(value>SOLAR_STYLE)value=0;if(style!=value){style=value;dirty=true;sunMinute=-1;if(solarMap())releaseScratch();}satellite=style==0||style==3;}
void Globe::setTheme(bool value){setStyle(value?0:1);}
void Globe::setSolar(time_t utc,bool enabled){
  bool valid=enabled&&utc>=1700000000;
  if(valid!=sunValid){sunValid=valid;dirty=true;sunMinute=-1;}
  if(!valid)return;
  int64_t min=utc/(solarMap()?60:300);if(min==sunMinute)return;sunMinute=min;
  struct tm t{};gmtime_r(&utc,&t);int year=t.tm_year+1900;
  Solar sun=solarAt(t.tm_yday,t.tm_hour*60.f+t.tm_min,(year%4==0&&(year%100!=0||year%400==0))?366:365);
  sunLat=sun.lat;sunLon=sun.lon;dirty=true;
}
void Globe::setTilt(bool enabled,float lonRate,float latRate){tiltControl=enabled;tiltLon=lonRate;tiltLat=latRate;}
bool Globe::update(uint32_t now) {
  if(!ready()) return false;
  float dt=previous?std::min(0.40f,(now-previous)/1000.0f):0.16f;
  previous=now;
  if(province&&!regional){if(!phaseStarted)phaseStarted=now;if(now-phaseStarted>=1200&&fabsf(shortestDelta(centerLon,targetLon))<2.f&&fabsf(centerLat-targetLat)<2.f){regional=true;targetLat=provinceLat;targetLon=provinceLon;desiredZoom=!strcmp(PROVINCES[province].code,"AR-C")?11.f:3.3f;desiredSolarScale=PROVINCE_SOLAR_SCALE[province];dirty=true;}}
  float diff=desiredZoom-zoom;if(fabsf(diff)>.01f){zoom+=diff*(1-expf(-dt*2.4f));dirty=true;}else if(diff!=0){zoom=desiredZoom;dirty=true;}
  float sd=desiredSolarScale-solarScale;if(fabsf(sd)>.01f){solarScale+=sd*(1-expf(-dt*2.4f));if(solarMap())dirty=true;}else if(sd!=0){solarScale=desiredSolarScale;if(solarMap())dirty=true;}
  if(freeSpin) {
    float dx=tiltControl?tiltLon:13.f,dy=tiltControl?tiltLat:0.f;
    if(fabsf(dx)>0.05f||fabsf(dy)>0.05f){centerLon=wrapLongitude(centerLon+dt*dx);centerLat=std::max(-85.f,std::min(85.f,centerLat+dt*dy));dirty=true;}
  }
  else if(haveFocus) {
    float dlon=shortestDelta(centerLon,targetLon), dlat=targetLat-centerLat;
    if(fabsf(dlon)>0.08f||fabsf(dlat)>0.08f) {
      // shortest-path interpolation, smooth and never blocks radio.
      float step=1-expf(-dt*(transition==0?2.5f:transition==2?6.f:4.f));
      centerLon=wrapLongitude(centerLon+step*dlon);centerLat+=step*dlat;dirty=true;
    } else if(dlon!=0||dlat!=0) {
      centerLon=targetLon;centerLat=targetLat;dirty=true;
    }
  }
  bool needs=dirty;dirty=false;return needs;
}
void Globe::ring(int x,int y,uint16_t col) {
  for(int dy=-8;dy<=8;dy++) for(int dx=-8;dx<=8;dx++) {
    int r=dx*dx+dy*dy;int px=x+dx,py=y+dy;
    if(px>=0&&px<D&&py>=0&&py<D&&((r>=39&&r<=56)||(r<=3)))
      pixels[py*D+px]=col;
  }
}
void Globe::recent(float lat,float lon){
 for(unsigned i=0;i<recentCount;i++)if(fabsf(recentLat[i]-lat)<.1f&&fabsf(recentLon[i]-lon)<.1f)return;
 if(recentCount<250)recentCount++;for(int i=recentCount-1;i>0;i--){recentLat[i]=recentLat[i-1];recentLon[i]=recentLon[i-1];}recentLat[0]=lat;recentLon[0]=lon;dirty=true;
}
uint16_t* Globe::drawRegional(uint16_t bg){
 if(!ready())return nullptr;
 const float a=centerLat*RAD,sc=sinf(a),cc=cosf(a), inv=1.f/((D*.5f-.5f)*zoom);
 Point sun=sunValid?project(sunLat,sunLon,centerLat,centerLon):Point{-0.35f,.42f,.84f};
 uint32_t hits=0;
 for(int y=0;y<D;y++){
  float v=(D*.5f-y-.5f)*inv;
  for(int x=0;x<D;x++){
   float u=(x+.5f-D*.5f)*inv,zs=1-u*u-v*v;if(zs<=0){pixels[y*D+x]=bg;continue;}
   float z=sqrtf(zs);Point pt=satellite?perspective(u,v,z):Point{u,v,z};
   float sl=std::max(-1.f,std::min(1.f,pt.y*cc+pt.z*sc));
   float lat=asinf(sl)/RAD,lon=wrapLongitude(centerLon+atan2f(pt.x,pt.z*cc-pt.y*sc)/RAD);
   int gx=int((lon-RG_WEST)/RG_STEP),gy=int((RG_NORTH-lat)/RG_STEP);
   uint8_t pid=provinceAt(lat,lon),cid=0;uint16_t tex=OCEAN;
   if(gx>=0&&gy>=0&&gx<RG_W&&gy<RG_H){int at=gy*RG_W+gx;cid=RG_LAND[at];tex=RG_PALETTE[RG_TEXTURE[at]];}
   else{int tx=std::min(ATLAS_W-1,std::max(0,int((lon+180)*ATLAS_W/360.f))),ty=std::min(ATLAS_H-1,std::max(0,int((90-lat)*ATLAS_H/180.f)));cid=ATLAS_FLASH[ty*ATLAS_W+tx];tex=W4BAssets::EARTH_PAL[W4BAssets::EARTH_TEX[(ty*W4BAssets::EARTH_H/ATLAS_H)*W4BAssets::EARTH_W+tx*W4BAssets::EARTH_W/ATLAS_W]];}
   float d=inv/RAD*.75f,dl=d/std::max(.35f,cosf(lat*RAD));bool selected=pid==province;
   bool edge=pid&&(provinceAt(lat+d,lon)!=pid||provinceAt(lat-d,lon)!=pid||provinceAt(lat,lon+dl)!=pid||provinceAt(lat,lon-dl)!=pid);
   int illum=sunValid?std::max(34,std::min(255,int(36+219*std::max(0.f,pt.x*sun.x+pt.y*sun.y+pt.z*sun.z)))):std::max(100,std::min(255,int(175+70*z-22*u)));
   uint16_t color=satellite?shade(tex,illum):shade(pid?palette[(pid*37u)%8]:cid?0x8E2E:OCEAN,illum);
   if(style==2||style==4||style==5){uint16_t land=style==2?0x24A4:style==4?0x35D1:0x12B6,sea=style==2?0x0100:style==4?0x092A:0x0812,border=style==2?0x47E6:style==4?0x9DF7:0x4FFF;color=cid?(edge?border:shade(land,std::max(100,illum))):sea;}else if(style==3)color=shade(color,130);else if(!satellite&&edge&&!selected)color=shade(color,150);
   if(selected){hits++;color=edge?OUTLINE:satellite?uint16_t(((color&0xF7DE)>>1)+((GOLD&0xF7DE)>>1)):shade(GOLD,std::max(190,illum));}
   pixels[y*D+x]=color;
  }
  if((y&7)==7)vTaskDelay(1);
 }
 litPixels=std::min(uint32_t(65535),hits/4);return pixels;
}
// Zoomed equirectangular viewport. Same canvas, same UTC solar model, local
// flash raster. Horizontal angle recurrence and one sin/cos per scanline.
uint16_t* Globe::drawSolarRegional(){
 const int W=SOLAR_W,H=SOLAR_H;
 const float spanLon=360.f/solarScale,spanLat=180.f/solarScale;
 const float viewLat=std::max(-90.f+spanLat*.5f,std::min(90.f-spanLat*.5f,centerLat));
 const float west=centerLon-spanLon*.5f,north=viewLat+spanLat*.5f;
 const float dx=spanLon/W,dy=spanLat/H,step=dx*RAD;
 const float cs=cosf(step),ss=sinf(step),start=(west+dx*.5f-sunLon)*RAD;
 const float c0=cosf(start),s0=sinf(start),sinSun=sinf(sunLat*RAD),cosSun=cosf(sunLat*RAD);
 uint32_t hits=0;
 for(int y=0;y<H;y++){
  const float lat=north-(y+.5f)*dy,la=lat*RAD;
  const float a=sinf(la)*sinSun,b=cosf(la)*cosSun;float c=c0,si=s0;
  const int ty=std::max(0,std::min(ATLAS_H-1,int((90.f-lat)*ATLAS_H/180.f)));
  const int sy=std::max(0,std::min(W4BAssets::EARTH_H-1,int((90.f-lat)*W4BAssets::EARTH_H/180.f)));
  const float gy=(RG_NORTH-lat)/RG_STEP;
  for(int x=0;x<W;x++){
   const float lon=wrapLongitude(west+(x+.5f)*dx);
   const float gx=(lon-RG_WEST)/RG_STEP;
   int tx=std::max(0,std::min(ATLAS_W-1,int((lon+180.f)*ATLAS_W/360.f)));
   int sx=tx*W4BAssets::EARTH_W/ATLAS_W;
   uint8_t id=ATLAS_FLASH[ty*ATLAS_W+tx];uint16_t tex;
   if(gx>=0&&gx<RG_W&&gy>=0&&gy<RG_H&&solarScale>=2.f){
    int at=int(gy)*RG_W+int(gx);id=RG_LAND[at];tex=RG_PALETTE[RG_TEXTURE[at]];
   }else tex=W4BAssets::EARTH_PAL[W4BAssets::EARTH_TEX[sy*W4BAssets::EARTH_W+sx]];
   if(!id&&(tex&31)>(tex>>11)+3)tex=uint16_t(((tex&0xF7DE)>>1)+((0x54DF&0xF7DE)>>1));
   float h=a+b*c,next=c*cs-si*ss;si=si*cs+c*ss;c=next;
   int light=sunValid?int(78+177*std::max(0.f,std::min(1.f,(h+.208f)/.208f))):220;
   uint8_t pid=provinceAt(lat,lon);
   bool edge=pid&&(provinceAt(lat+dy*.75f,lon)!=pid||provinceAt(lat-dy*.75f,lon)!=pid||provinceAt(lat,lon+dx*.75f)!=pid||provinceAt(lat,lon-dx*.75f)!=pid);
   uint16_t col=shade(tex,light);if(edge)col=shade(col,185);
   bool selected=province?pid==province:highlightTarget&&targetId&&id==targetId;
   if(selected){++hits;col=edge?OUTLINE:uint16_t(((col&0xF7DE)>>1)+((shade(GOLD,std::max(145,light))&0xF7DE)>>1));}
   pixels[y*W+x]=col;
  }
  if((y&7)==7)vTaskDelay(1);
 }
 auto mark=[&](float la,float lo,uint16_t col,int radius){
  float rel=wrapLongitude(lo-centerLon);
  if(fabsf(rel)>spanLon*.5f||la<north-spanLat||la>north)return;
  int x=int((rel/spanLon+.5f)*W),y=int((north-la)*H/spanLat);
  for(int j=-radius;j<=radius;j++)for(int k=-radius;k<=radius;k++)
   if(x+k>=0&&x+k<W&&y+j>=0&&y+j<H&&j*j+k*k<=radius*radius&&(radius<4||j*j+k*k>=9||j*j+k*k<=1))pixels[(y+j)*W+x+k]=col;
 };
 if(history)for(unsigned i=0;i<recentCount;i++)mark(recentLat[i],recentLon[i],0x3FFE,2);
 if(!province&&haveFocus&&highlightTarget)mark(targetLat,targetLon,OUTLINE,5);
 if(sunValid)mark(sunLat,sunLon,GOLD,3);
 litPixels=std::min(uint32_t(65535),hits);return pixels;
}
// Equirectangular view: one reused canvas, no second framebuffer or atlas scratch.
uint16_t* Globe::drawSolar(){
 if(!ready())return nullptr;
 if(solarScale>1.01f)return drawSolarRegional();
 const int W=SOLAR_W,H=SOLAR_H;
 const float step=2*PI_F/W,cs=cosf(step),ss=sinf(step);
 float start=(centerLon-180.f+180.f/W-sunLon)*RAD;
 float c0=cosf(start),s0=sinf(start),sinSun=sinf(sunLat*RAD),cosSun=cosf(sunLat*RAD);
 int base=int((wrapLongitude(centerLon-180.f)+180.f)*ATLAS_W/360.f);
 uint32_t hits=0;
 for(int y=0;y<H;y++){
  float lat=(90.f-(y+.5f)*180.f/H)*RAD;
  float a=sinf(lat)*sinSun,b=cosf(lat)*cosSun,c=c0,si=s0;
  int ty=y*ATLAS_H/H,sy=y*W4BAssets::EARTH_H/H;
  for(int x=0;x<W;x++){
   int tx=(base+x*ATLAS_W/W)%ATLAS_W,sx=tx*W4BAssets::EARTH_W/ATLAS_W;
   uint8_t id=ATLAS_FLASH[ty*ATLAS_W+tx];
   uint16_t tex=W4BAssets::EARTH_PAL[W4BAssets::EARTH_TEX[sy*W4BAssets::EARTH_W+sx]];
   // Lift blue water tones in the daylight palette so the terminator is legible.
   if(!id&&(tex&31)>(tex>>11)+3)tex=uint16_t(((tex&0xF7DE)>>1)+((0x54DF&0xF7DE)>>1));
   float h=a+b*c;float next=c*cs-si*ss;si=si*cs+c*ss;c=next;
   // Smooth civil/nautical twilight (0 to -12 degrees); night never black.
   int light=sunValid?int(78+177*std::max(0.f,std::min(1.f,(h+.208f)/.208f))):220;
   bool edge=id&&(ATLAS_FLASH[ty*ATLAS_W+(tx+1)%ATLAS_W]!=id||ATLAS_FLASH[ty*ATLAS_W+(tx+ATLAS_W-1)%ATLAS_W]!=id||(ty&&ATLAS_FLASH[(ty-1)*ATLAS_W+tx]!=id)||(ty+1<ATLAS_H&&ATLAS_FLASH[(ty+1)*ATLAS_W+tx]!=id));
   uint16_t col=shade(tex,light);
   if(edge)col=shade(col,185);
   if(highlightTarget&&targetId&&id==targetId){hits++;col=edge?OUTLINE:uint16_t(((col&0xF7DE)>>1)+((GOLD&0xF7DE)>>1));}
   pixels[y*W+x]=col;
  }
  if((y&7)==7)vTaskDelay(1);
 }
 auto mark=[&](float la,float lo,uint16_t col,int radius){
  int x=int((wrapLongitude(lo-centerLon)+180.f)*W/360.f),y=int((90.f-la)*H/180.f);
  for(int j=-radius;j<=radius;j++)for(int k=-radius;k<=radius;k++)if(y+j>=0&&y+j<H&&j*j+k*k<=radius*radius&&(radius<4||j*j+k*k>=9||j*j+k*k<=1))pixels[(y+j)*W+(x+k+W)%W]=col;
 };
 if(history)for(unsigned i=0;i<recentCount;i++)mark(recentLat[i],recentLon[i],0x3FFE,2);
 if(haveFocus&&highlightTarget)mark(targetLat,targetLon,OUTLINE,5);
 if(sunValid)mark(sunLat,sunLon,GOLD,3);
 litPixels=std::min(uint32_t(65535),hits);return pixels;
}
uint16_t* Globe::draw(uint16_t bg) {
  if(solarMap())return drawSolar();
  if(regional&&zoom>1.6f)return drawRegional(bg);
  if(!ready()||!ensureScratch()){dirty=true;return nullptr;}
  float a=centerLat*RAD, sc=sinf(a),cc=cosf(a);
  int lonBase=int(lroundf((centerLon+180)*ATLAS_W/360.f));
  litPixels=0;
  Point sun=sunValid?project(sunLat,sunLon,centerLat,centerLon):Point{-0.35f,0.42f,0.84f};
  // Store one source texture color per sample in a separate scratch array.
  // It aliases no framebuffer and is allocated once in PSRAM.

  // Inverse orthographic projection. Sample each 2x2 LCD block once,
  // calculate borders in a second pass; no floating point trig per pixel.
  for(int y=0;y<N;y++) {
    float v=(N/2.f-y-.5f)/(N/2.f-.5f);
    for(int x=0;x<N;x++) {
      int pos=y*N+x;float u=(x+.5f-N/2.f)/(N/2.f-.5f);
      uint16_t normal=normals[pos];
      if(!normal) { ids[pos]=0;continue; }
      float z=(normal-1)/32766.f;
      Point pt=satellite?perspective(u,v,z):Point{u,v,z};
      float sinLat=pt.y*cc+pt.z*sc;
      int lut=std::max(0,std::min(1024,int((sinLat+1)*512+.5f)));
      int ty=std::min(ATLAS_H-1,int(asinTable[lut]));
      float q=pt.z*cc-pt.y*sc, ax=fabsf(pt.x),ay=fabsf(q);
      int absang=0;
      if(ax>ay) absang=ATLAS_W/4-atanTable[std::min(1024,int(ay/ax*1024))];
      else if(ay>0) absang=atanTable[std::min(1024,int(ax/ay*1024))];
      if(q<0) absang=ATLAS_W/2-absang;
      int tx=(lonBase+(pt.x<0?-absang:absang)+ATLAS_W)%ATLAS_W;
      ids[pos]=ATLAS_FLASH[ty*ATLAS_W+tx];
      if(satellite&&textureColors){
        int sx=tx*W4BAssets::EARTH_W/ATLAS_W,sy=ty*W4BAssets::EARTH_H/ATLAS_H;
        textureColors[pos]=W4BAssets::EARTH_PAL[W4BAssets::EARTH_TEX[sy*W4BAssets::EARTH_W+sx]];
      }
      if(highlightTarget&&targetId&&ids[pos]==targetId) litPixels++;
    }
    if((y&31)==31) vTaskDelay(1);
  }
  for(int y=0;y<N;y++) for(int x=0;x<N;x++) {
    int pos=y*N+x;uint16_t normal=normals[pos],c=bg;
    if(normal) {
      uint8_t id=ids[pos];float z=(normal-1)/32766.f;
      bool edge=(x>0&&ids[pos-1]!=id)||(x<N-1&&ids[pos+1]!=id)||
        (y>0&&ids[pos-N]!=id)||(y<N-1&&ids[pos+N]!=id);
      float nx=(x+.5f-N/2.f)/(N/2.f-.5f),ny=(N/2.f-y-.5f)/(N/2.f-.5f);
      Point pt=satellite?perspective(nx,ny,z):Point{nx,ny,z};
      float daylight=pt.x*sun.x+pt.y*sun.y+pt.z*sun.z;
      int illumination=sunValid?std::max(23,std::min(255,int(28+227*std::max(0.f,daylight)+45*std::max(0.f,daylight+0.16f)))):std::max(75,std::min(255,int(125+100*z-35*nx+32*ny)));
      bool highlighted=highlightTarget&&targetId&&id==targetId;
      if(style==2||style==4||style==5){
        uint16_t land=style==2?0x24A4:style==4?0x35D1:0x12B6,sea=style==2?0x0100:style==4?0x092A:0x0812;
        uint16_t border=style==2?0x47E6:style==4?0x9DF7:0x4FFF;
        c=highlighted?(edge?OUTLINE:shade(GOLD,std::max(175,illumination))):id?(edge?border:shade(land,std::max(100,illumination))):sea;
        if(!highlighted&&style==2&&((x%20==0)||(y%20==0)))c=shade(border,80);
        if(z<.095f&&!highlighted)c=border;
      }else if(style==3){
        // Derived night palette (not a measured city-light raster).
        uint16_t base=textureColors[pos];
        c=highlighted?(edge?OUTLINE:shade(GOLD,std::max(155,illumination))):id?shade(base, std::max(35,illumination/2)):shade(0x0875,std::max(40,illumination/2));
        if(id&&edge&&!highlighted)c=0x5289;
        if(id&&daylight<0&&!highlighted&&((uint32_t(pos)*2654435761u)%83u)==0)c=0xFD48;
      }else if(satellite&&textureColors){
        uint16_t tex=shade(textureColors[pos],illumination);
        if(highlighted) c=edge?OUTLINE:((tex&0xF7DE)>>1)+((shade(GOLD,std::max(120,illumination))&0xF7DE)>>1);
        else c=tex;
        if(z<0.14f&&!highlighted)c=shade(0x653F,std::max(80,illumination));
      }else{
        if(highlighted)c=edge?OUTLINE:shade(GOLD,std::max(170,illumination));
        else if(id)c=shade(id==255?0xA5F1:palette[(id*37u)%8],edge?illumination*66/100:illumination);
        else c=shade(OCEAN,illumination);
        if(z<.075f&&!highlighted)c=shade(0x651A,std::max(90,illumination));
      }
    }
    else if(satellite && ((uint32_t(pos)*2654435761u)%4093u)==0)c=0x9CD4;
    int p=(y*2)*D+x*2;
    pixels[p]=pixels[p+1]=pixels[p+D]=pixels[p+D+1]=c;
  }
  // The label point is estimated, not a station's coordinates; for microstates
  // or missing raster pixels the marker is the honest fallback.
  if(haveFocus&&highlightTarget) {
    Point p=project(targetLat,targetLon,centerLat,centerLon);
    if(p.z>(satellite?1.f/4.5f:0.1f)){if(satellite)p=perspectiveProject(p);ring(int(D/2+p.x*(D/2-2)),int(D/2-p.y*(D/2-2)),OUTLINE);}
  }
  if(history){for(unsigned i=0;i<recentCount;i++){Point p=project(recentLat[i],recentLon[i],centerLat,centerLon);if(p.z>.2f){if(satellite)p=perspectiveProject(p);int x=int(D/2+p.x*(D/2-2)),y=int(D/2-p.y*(D/2-2));for(int j=-2;j<=2;j++)for(int k=-2;k<=2;k++)if(j*j+k*k<=4&&x+k>=0&&x+k<D&&y+j>=0&&y+j<D)pixels[(y+j)*D+x+k]=0x3FFE;}}}
  return pixels;
}
}
