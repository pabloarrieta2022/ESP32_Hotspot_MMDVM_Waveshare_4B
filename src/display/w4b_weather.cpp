#include "src/system/w4b_health.h"
#include "src/display/w4b_weather.h"
#include "src/display/w4b_ui_settings.h"
#include "src/display/w4b_desktop.h"
#include "src/display/w4b_local_hw.h"
#include "src/system/system_ntp.h"
#include "src/display/w4b_weather_ca.h"
#include "src/system/system_activity.h"
#include "src/system/w4b_ota.h"
#include "src/system/system_logger.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <time.h>
#include <atomic>
#include <cmath>
#include <algorithm>
#include <esp_heap_caps.h>
namespace W4BUI {
static Weather data;static WeatherDiagnostic diagnostic;static portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
static char jobRelay[32]={};
static std::atomic<uint8_t> wxReason{0};
static std::atomic<bool> refresh{false};
static std::atomic<bool> running{false};static std::atomic<uint32_t> due{0};static std::atomic<uint8_t> requestedCity{255};
void requestWeatherRefresh(){refresh.store(true);}
const char* weatherStatus(){switch(wxReason.load()){case 1:return "Esperando Wi-Fi";case 2:return "Esperando NTP / RTC";case 3:return "Radio u OTA activa";case 4:return "RAM / bloque insuficiente";case 5:return "Recursos ocupados";case 6:return "Esperando datos LAN";case 7:return "Error HTTPS / JSON";case 8:return "Actualizado";case 9:return "Suspendido";case 10:return "Consultando";case 11:return "Error HTTP";case 12:return "Error conexion / TLS";case 13:return "JSON invalido";case 14:return "Respuesta incompleta";case 15:return "RAM baja en consulta";case 16:return "Consulta interrumpida";default:return "Pendiente";}}
static void why(uint8_t reason){auto old=wxReason.exchange(reason);if(old!=reason)trace(TR_WEATHER,reason==4||reason==7||reason>=11?TL_WARN:TL_INFO,weatherStatus());}
Weather weather(){portENTER_CRITICAL(&mux);Weather w=data;portEXIT_CRITICAL(&mux);return w;}
static void publish(Weather w){portENTER_CRITICAL(&mux);data=w;portEXIT_CRITICAL(&mux);}
WeatherDiagnostic weatherDiagnostic(){portENTER_CRITICAL(&mux);auto d=diagnostic;portEXIT_CRITICAL(&mux);return d;}
static void setDiagnostic(WeatherDiagnostic d){portENTER_CRITICAL(&mux);diagnostic=d;portEXIT_CRITICAL(&mux);}
static WeatherDiagnostic snapshot(){WeatherDiagnostic d;d.ram=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);d.block=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);d.psram=ESP.getFreePsram();return d;}
uint32_t weatherAgeMinutes(const Weather& w){time_t now=time(nullptr);if(now<1700000000&&localRtcValid())now=localRtcTime();if(w.epoch>=1700000000&&now>=w.epoch)return uint32_t((now-w.epoch)/60);return w.fromFlash?UINT32_MAX:uint32_t((millis()-w.updated)/60000);}
class WxAllocator:public ArduinoJson::Allocator{public:void* allocate(size_t n)override{return heap_caps_malloc(n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);}void deallocate(void*p)override{free(p);}void* reallocate(void*p,size_t n)override{return heap_caps_realloc(p,n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);}};
struct CacheRecord{uint32_t magic;uint8_t city,source;int16_t code,day;time_t epoch;float temp,apparent,humidity,wind;};
static constexpr uint32_t CACHE_MAGIC=0x57344232;
static bool cacheValid(const CacheRecord& c){return c.magic==CACHE_MAGIC&&c.city<cityCount&&c.source<=2&&c.epoch>=1700000000&&isfinite(c.temp)&&c.temp>=-100&&c.temp<=75&&isfinite(c.apparent)&&c.apparent>=-120&&c.apparent<=90&&isfinite(c.humidity)&&c.humidity>=0&&c.humidity<=100&&isfinite(c.wind)&&c.wind>=0&&c.wind<=400&&c.code>=0&&c.code<=99&&(c.day==0||c.day==1);}
static void serviceCache(uint8_t city){
 static bool loaded=false;static CacheRecord saved{};if(running.load()||W4BOta::state()!=W4BOta::Idle)return;
 if(!loaded){Preferences p;if(p.begin("w4b_wxcache",true)){if(p.getBytesLength("sample")==sizeof(saved))p.getBytes("sample",&saved,sizeof(saved));p.end();}loaded=true;}
 if(!cacheValid(saved))saved={};
 auto w=weather();if((!w.valid||w.city!=city)&&cacheValid(saved)&&saved.city==city){Weather d;d.valid=true;d.fromFlash=true;d.city=saved.city;d.viaRelay=saved.source==1;d.viaPush=saved.source==2;d.epoch=saved.epoch;d.temp=saved.temp;d.apparent=saved.apparent;d.humidity=saved.humidity;d.wind=saved.wind;d.code=saved.code;d.day=saved.day;d.updated=millis();d.status=1;publish(d);w=d;}
 if(!activationAllowed()||!w.valid||w.fromFlash||w.city!=city||w.epoch<1700000000)return;
 if(cacheValid(saved)&&saved.city==city&&w.epoch<saved.epoch+3600)return;
 CacheRecord c{};c.magic=CACHE_MAGIC;c.city=city;c.source=w.viaPush?2:w.viaRelay?1:0;c.epoch=w.epoch;c.temp=w.temp;c.apparent=w.apparent;c.humidity=w.humidity;c.wind=w.wind;c.code=w.code;c.day=w.day;
 if(!cacheValid(c))return;
 static uint32_t lastWrite=0;if(lastWrite&&millis()-lastWrite<60000)return;lastWrite=millis();
 Preferences p;if(p.begin("w4b_wxcache",false)){if(p.putBytes("sample",&c,sizeof(c))==sizeof(c))saved=c;p.end();}
}
bool receiveWeather(uint8_t city,float t,float a,float h,float w,int code,int day){
 auto s=settings();if(!s.weather||!s.weatherPush||city!=s.city||city>=cityCount||!isfinite(t)||t<-100||t>75||!isfinite(a)||a<-120||a>90||!isfinite(h)||h<0||h>100||!isfinite(w)||w<0||w>400||code<0||code>99||(day!=0&&day!=1))return false;
 Weather d;d.valid=true;d.viaPush=true;d.city=city;d.temp=t;d.apparent=a;d.humidity=h;d.wind=w;d.code=code;d.day=day;d.updated=millis();d.epoch=time(nullptr);d.status=1;why(8);publish(d);if(wanted(WEATHER))setState(WEATHER,READY);return true;
}
const char* weatherLabel(int c){
 if(c==0)return "Despejado";if(c<=2&&c>=1)return "Algo nublado";if(c==3)return "Nublado";if(c==45||c==48)return "Niebla";if(c>=51&&c<=57)return "Llovizna";if(c>=61&&c<=67)return "Lluvia";if(c>=71&&c<=77)return "Nieve";if(c>=80&&c<=86)return "Chaparrones";if(c>=95&&c<=99)return "Tormenta";return "Sin datos";
}
static void fetch(uint8_t city){
 Weather next=weather();if(next.city!=city){next=Weather{};next.city=city;}next.busy=true;publish(next);
 bool ok=false;uint8_t failure=15;auto diag=snapshot();bool relay=jobRelay[0]!=0;
 if(wanted(WEATHER)&&activationAllowed()&&resources(relay?11000:13500,relay?3500:4500,256000)&&!audioPending()){
  WiFiClientSecure tls;WiFiClient plain;NetworkClient& client=relay?static_cast<NetworkClient&>(plain):static_cast<NetworkClient&>(tls);
  if(!relay){tls.setCACert(W4B_WEATHER_CA);tls.setHandshakeTimeout(4);}
  HTTPClient http;http.setConnectTimeout(5000);http.setTimeout(5000);http.setReuse(false);http.useHTTP10(true);
  const City& c=cities[city];
  String url=(relay?String("http://")+jobRelay+"/weather?latitude=":String("https://api.open-meteo.com/v1/forecast?latitude="))+String(c.lat,2)+"&longitude="+String(c.lon,2)+(relay?"":"&current=temperature_2m,apparent_temperature,relative_humidity_2m,wind_speed_10m,weather_code,is_day");
  failure=12;if(http.begin(client,url)){
   int rc=http.GET();int len=http.getSize();diag.http=rc;char tlsMsg[96];if(!relay&&rc<0)diag.tls=tls.lastError(tlsMsg,sizeof(tlsMsg));failure=rc<0?12:rc!=200?11:14;
   if(rc==200&&len<=4096&&!radioBusy()&&!audioPending()&&wanted(WEATHER)&&W4BOta::state()==W4BOta::Idle){
    // HTTP/1.0 eliminates transfer chunk framing. Several servers omit Content-Length;
    // accept a closed stream or full declared length, bounded to 4096 bytes in PSRAM.
    char* body=(char*)heap_caps_malloc(4097,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    int used=0;uint32_t start=millis();auto* stream=http.getStreamPtr();
    if(body&&stream){
     while(used<4096&&(len<0||used<len)&&millis()-start<5000&&wanted(WEATHER)&&!audioPending()&&!radioBusy()&&W4BOta::state()==W4BOta::Idle){
      int avail=stream->available();if(avail>0){int n=std::min(avail,std::min(4096-used,len<0?4096:len-used));int r=stream->read((uint8_t*)body+used,n);if(r>0)used+=r;}
      else if(!client.connected())break;else vTaskDelay(pdMS_TO_TICKS(20));
     }body[used]=0;
    }
    diag.bytes=used;if(!body)failure=15;bool complete=body&&used>0&&(len>=0?used==len:used<4096)&&!radioBusy()&&!audioPending()&&wanted(WEATHER)&&W4BOta::state()==W4BOta::Idle;
    WxAllocator alloc;JsonDocument filter(&alloc);filter["current"]=true;JsonDocument doc(&alloc);if(complete)failure=13;
    if(complete&&!deserializeJson(doc,body,used,DeserializationOption::Filter(filter))){
     JsonObject cur=doc["current"];
     if(!cur.isNull()&&cur["temperature_2m"].is<float>()&&cur["weather_code"].is<int>()){
      float t=cur["temperature_2m"].as<float>(),a=cur["apparent_temperature"]|t,h=cur["relative_humidity_2m"]|0.f,w=cur["wind_speed_10m"]|0.f;int code=cur["weather_code"].as<int>();
      if(isfinite(t)&&t>=-100&&t<=75&&isfinite(a)&&isfinite(h)&&h>=0&&h<=100&&isfinite(w)&&w>=0&&code>=0&&code<=99){next.valid=true;next.fromFlash=false;next.viaRelay=relay;next.viaPush=false;next.temp=t;next.apparent=a;next.humidity=h;next.wind=w;next.code=code;next.day=cur["is_day"]|1;next.updated=millis();next.epoch=time(nullptr);ok=true;}
     }
    }
    free(body);
   }
   http.end();
  }client.stop();
 }
 next.busy=false;next.status=ok?1:2;if(!wanted(WEATHER)||radioBusy()||audioPending()||W4BOta::state()!=W4BOta::Idle)failure=16;setDiagnostic(diag);why(ok?8:failure);if(ok)event(TR_WEATHER,TL_INFO,"Clima actualizado");
 auto s=settings();if(s.weather&&s.city==city){if(ok||wanted(WEATHER))publish(next);else{Weather old=weather();old.busy=false;publish(old);}setState(WEATHER,wanted(WEATHER)?(ok?READY:failure==15?LOW_MEMORY:ERROR):SUSPENDED);}
 else {publish(Weather{});if(!s.weather)setState(WEATHER,OFF);}
 due.store(millis()+(ok?uint32_t(WEATHER_PERIODS[desktop().weatherPeriod])*60000u:(wanted(WEATHER)?60000:0)));
}
static void task(void*){uint8_t city=requestedCity.load();fetch(city);running.store(false);releaseTransient(WEATHER);W4BHealth::stackSample(W4BHealth::WEATHER);vTaskDelete(nullptr);}
void startWeather(){
 static bool wasEnabled=false;auto s=settings();
 if(!s.weather){if(running.load())setState(WEATHER,STOPPING);else{if(wasEnabled)publish(Weather{});setState(WEATHER,OFF);}wasEnabled=false;return;}
 if(!wanted(WEATHER)){if(running.load())setState(WEATHER,STOPPING);else setState(WEATHER,SUSPENDED);why(9);wasEnabled=true;return;}
 if(running.load())return;
 serviceCache(s.city);
 static bool wasPush=false;if(s.weatherPush){wasPush=true;auto w=weather();bool valid=w.valid&&w.city==s.city;why(valid&&!w.fromFlash?8:6);setState(WEATHER,valid?READY:WAITING);return;}
 char relay[32];weatherRelay(relay,sizeof(relay));bool viaRelay=relay[0]!=0;bool changed=wasPush||!wasEnabled||s.city!=requestedCity.load()||strcmp(relay,jobRelay);wasEnabled=true;wasPush=false;uint32_t now=millis();
 static bool connected=false;bool wifi=WiFi.status()==WL_CONNECTED;bool reconnect=wifi&&!connected;connected=wifi;bool forced=refresh.exchange(false)||reconnect;if(!changed&&!forced&&(int32_t)(now-due.load())<0){if(weather().valid&&weather().city==s.city)setState(WEATHER,READY);return;}
 
 if(WiFi.status()!=WL_CONNECTED){why(1);setState(WEATHER,WAITING);if(forced)refresh.store(true);return;}
 if(!viaRelay&&time(nullptr)<1700000000){why(2);setState(WEATHER,WAITING);if(forced)refresh.store(true);return;}
 if(!activationAllowed()||audioPending()){why(3);setState(WEATHER,WAITING);if(forced)refresh.store(true);return;}

 // initTlsPsram() already switches mbedTLS allocations into PSRAM. Protect internal DMA/lwIP reserve.
 if(!resources(viaRelay?16500:18500,viaRelay?4500:6000,256000)){setDiagnostic(snapshot());why(4);setState(WEATHER,LOW_MEMORY);due.store(now+15000);requestedCity.store(s.city);strlcpy(jobRelay,relay,sizeof(jobRelay));return;}
 if(!claimTransient(WEATHER)){why(5);setState(WEATHER,WAITING);if(forced)refresh.store(true);return;}
 strlcpy(jobRelay,relay,sizeof(jobRelay));requestedCity.store(s.city);due.store(now+60000);running.store(true);why(10);setState(WEATHER,RUNNING);
 if(xTaskCreatePinnedToCore(task,"W4B weather",viaRelay?5120:6144,nullptr,1,nullptr,0)!=pdPASS){running.store(false);releaseTransient(WEATHER);setDiagnostic(snapshot());why(15);setState(WEATHER,LOW_MEMORY);}
}
}
