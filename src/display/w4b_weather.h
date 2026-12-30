#pragma once
#include <Arduino.h>
namespace W4BUI {
struct Weather {
 bool valid=false, busy=false, viaRelay=false,viaPush=false,fromFlash=false;
 uint8_t city=255;
 float temp=0,apparent=0,humidity=0,wind=0;
 int code=-1,day=1;
 uint32_t updated=0;
 time_t epoch=0;
 uint8_t status=0; // 0 waiting, 1 OK, 2 connection error, 3 disabled, 4 waiting NTP
};
struct WeatherDiagnostic {int http=0,tls=0,bytes=0;uint32_t ram=0,block=0,psram=0;};
WeatherDiagnostic weatherDiagnostic();
uint32_t weatherAgeMinutes(const Weather& w);
void startWeather();
void requestWeatherRefresh();
const char* weatherStatus();
bool receiveWeather(uint8_t city,float temp,float apparent,float humidity,float wind,int code,int day);
Weather weather();
const char* weatherLabel(int code);
}
