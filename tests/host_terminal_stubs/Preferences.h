#pragma once
#include <cstdint>
#include <cstring>
#include <cstddef>
inline uint16_t savedInterop=1024;
inline uint8_t savedTerm=0,savedAgc=1,savedGain=50,savedWide=0;
struct Preferences{
 bool begin(const char*,bool){return true;}
 uint8_t getUChar(const char*k,uint8_t d){
  return !strcmp(k,"w4b_term14")?savedTerm:!strcmp(k,"w4b_agc15")?savedAgc:!strcmp(k,"w4b_micgain")?savedGain:!strcmp(k,"w4b_ysfvw")?savedWide:d;
 }
 size_t putUChar(const char*k,uint8_t v){
  if(!strcmp(k,"w4b_term14"))savedTerm=v;else if(!strcmp(k,"w4b_agc15"))savedAgc=v;else if(!strcmp(k,"w4b_micgain"))savedGain=v;else if(!strcmp(k,"w4b_ysfvw"))savedWide=v;return 1;
 }
 uint16_t getUShort(const char*,uint16_t){return savedInterop;}
 size_t putUShort(const char*,uint16_t v){savedInterop=v;return 2;}
 void end(){}
};
