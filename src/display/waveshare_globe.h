// Orthographic, country-indexed globe. All large buffers live in PSRAM.
#pragma once
#include <Arduino.h>
#include <time.h>
namespace W4BGlobe {
constexpr int DIAMETER=320, SAMPLE=DIAMETER/2, SOLAR_W=448, SOLAR_H=224;
constexpr uint8_t SOLAR_STYLE=6;
static_assert(SOLAR_W*SOLAR_H<=DIAMETER*DIAMETER,"reuse existing canvas");
class Globe {
public:
  bool begin();
  void end();
  ~Globe(){end();}
  Globe()=default; Globe(const Globe&)=delete; Globe& operator=(const Globe&)=delete;
  bool solarMap() const { return style==SOLAR_STYLE; }
  bool solarValid() const { return sunValid; }
  bool ready() const { return pixels != nullptr; }
  void focus(float lat,float lon,const char* iso,bool instant=false,bool highlight=true);
  void setStyle(uint8_t style);
  void setTransition(uint8_t speed){transition=speed>2?1:speed;}
  bool transitioning() const;
  void releaseScratch();
  bool scratchReady()const{return ids&&normals&&textureColors;}
  void invalidate(){dirty=true;}
  void clearFocus();
  void pan(float dLat,float dLon);
  void focusProvince(uint8_t id);
  float zoomLevel()const{return zoom;}
  float solarZoomLevel()const{return solarScale;}
  void spin(bool value);
  bool spinning() const { return freeSpin; }
  bool focused() const { return haveFocus; }
  void setTheme(bool satellite);
  void setSolar(time_t utc,bool enabled);
  void setTilt(bool enabled,float lonRate,float latRate);
  bool update(uint32_t now);
  uint16_t* draw(uint16_t background);
  uint16_t visibleCountryPixels() const { return litPixels; }
private:
  uint8_t *ids=nullptr;
  uint16_t *pixels=nullptr, *normals=nullptr, *textureColors=nullptr;
  uint16_t asinTable[1025]{}, atanTable[1025]{};
  float centerLat=12,centerLon=-60,targetLat=12,targetLon=-60;
  bool freeSpin=true,haveFocus=false,dirty=true;
  uint8_t targetId=0,style=0,transition=1;bool highlightTarget=true;
  uint8_t province=0;float zoom=1.f,desiredZoom=1.f,provinceLat=0,provinceLon=0;uint32_t phaseStarted=0;bool regional=false;
  float solarScale=1.f,desiredSolarScale=1.f;
  uint16_t* drawSolar();
  uint16_t* drawSolarRegional();
  uint16_t* drawRegional(uint16_t bg);
  bool ensureScratch();
  uint32_t previous=0;
  bool satellite=false,sunValid=false,tiltControl=false;
  float sunLat=0,sunLon=0,tiltLon=0,tiltLat=0;
  int64_t sunMinute=-1;
  uint16_t litPixels=0;
  
  float recentLat[250]{},recentLon[250]{};uint8_t recentCount=0;
public:
  void recent(float lat,float lon);void showRecent(bool on){if(history!=on){history=on;dirty=true;}}
  void clearRecent(){recentCount=0;dirty=true;}
private:
  bool history=false;
  void ring(int x,int y,uint16_t col);
};
}
