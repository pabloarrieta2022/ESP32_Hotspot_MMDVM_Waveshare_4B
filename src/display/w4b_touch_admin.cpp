#include "src/display/w4b_touch_admin.h"
#include "src/display/w4b_ui_settings.h"
#include "src/system/w4b_ota.h"
#include <esp_heap_caps.h>
#include <nvs.h>
#include <atomic>
#include <cstdlib>
#include <cstring>

namespace W4BAdmin {
namespace {
std::atomic<uint8_t> phase{CLOSED}, lang{0};
std::atomic<bool> abandon{false};
Draft *draft=nullptr;
Handler handlers[FORM_COUNT]{};
void wipe(void *ptr,size_t n){volatile char *p=(volatile char*)ptr;while(n--)*p++=0;}
void discard(){if(draft){wipe(draft,sizeof(Draft));heap_caps_free(draft);draft=nullptr;}phase.store(CLOSED);}
uint32_t hashValue(uint32_t h,const String &s){for(size_t i=0;i<s.length();i++)h=(h^uint8_t(s[i]))*16777619u;return (h^255u)*16777619u;}
bool quiet(){return !W4BUI::radioBusy()&&W4BOta::state()==W4BOta::Idle;}
}
bool Request::hasArg(const char* key){
 if(web_)return web_->hasArg(key);
 const Form &f=forms[draft_->form];
 for(unsigned i=0;i<f.count;i++)if(!strcmp(key,f.fields[i].key))return true;
 return false;
}
String Request::arg(const char* key){
 if(web_)return web_->arg(key);
 const Form &f=forms[draft_->form];
 for(unsigned i=0;i<f.count;i++)if(!strcmp(key,f.fields[i].key)){if(f.fields[i].kind==B&&!strcmp(key,"enable"))return String(!strcmp(draft_->value[i],"1")?"true":"false");return String(draft_->value[i]);}
 return String();
}
void Request::send(int code,const char*mime,const String&body){
 if(web_)web_->send(code,mime,body);
 else draft_->code=code; // exclude response strings: they can contain credentials
}
void bind(WebServer &web,const char* route,Handler cb){
 for(unsigned i=0;i<FORM_COUNT;i++)if(forms[i].route&&!strcmp(route,forms[i].route))handlers[i]=cb;
 WebServer* w=&web;
 web.on(route,HTTP_POST,[w,cb](){Request req(*w);cb(req);});
}
State state(){return State(phase.load());}
bool open(uint8_t id){
 if(abandon.load()&&phase.load()!=LOADING&&phase.load()!=SAVING&&phase.load()!=CLOSED)discard();
 if(id>=FORM_COUNT||phase.load()!=CLOSED)return false;
 draft=(Draft*)heap_caps_calloc(1,sizeof(Draft),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
 if(!draft)return false;
 draft->form=id;abandon.store(false);phase.store(LOADING);return true;
}
Draft* editable(){auto s=state();return s==READY||s==FAILED||s==BUSY?draft:nullptr;}
bool validate(const Field& f,const char*s){
 size_t n=strlen(s);
 if(n>MAX_VALUE)return false;
 if(f.kind==R)return !strcmp(s,f.get().c_str());
 if(f.kind==T||f.kind==S){if(!strcmp(f.key,"path")&&(n<2||s[0]!='/'||strstr(s,"..")))return false;if(!strcmp(f.key,"source")&&strcmp(s,"dmr")&&strcmp(s,"espnow"))return false;if(!strcmp(f.key,"module")&&(n!=1||s[0]<'A'||s[0]>'Z'))return false;if(n<size_t(f.lo)||n>size_t(f.hi))return false;for(size_t i=0;i<n;i++)if((unsigned char)s[i]<32)return false;return true;}
 if(f.kind==B)return !strcmp(s,"0")||!strcmp(s,"1");
 if(!n)return false;
 unsigned i=(f.kind==N&&s[0]=='-')?1:0;if(i==n)return false;
 for(;i<n;i++)if(!((s[i]>='0'&&s[i]<='9')||(f.kind==H&&((s[i]>='a'&&s[i]<='f')||(s[i]>='A'&&s[i]<='F')))))return false;
 if(n>11||(f.kind==H&&n>3))return false;
 char* end=nullptr;long long v=strtoll(s,&end,f.kind==H?16:10);
 return end&&!*end&&v>=f.lo&&v<=f.hi;
}
bool submit(){
 Draft*d=editable();if(!d)return false;
 const Form&f=forms[d->form];for(unsigned i=0;i<f.count;i++)if(!validate(f.fields[i],d->value[i]))return false;
 phase.store(SAVING);return true;
}
void close(){
 auto p=state();if(p==LOADING||p==SAVING){abandon.store(true);return;}if(p!=CLOSED)discard();
}
void service(){
 auto p=state();
 if(p!=LOADING&&p!=SAVING)return;
 // Display task cannot free draft while a command is pending.
 if(abandon.load()){discard();return;}
 Draft &d=*draft;const Form&f=forms[d.form];
 State result=READY;
 if(!handlers[d.form])result=UNAVAILABLE;
 else if(!quiet()||!W4BUI::resources(6500,1500,0))result=p==LOADING?UNAVAILABLE:BUSY;
 else {
  uint32_t h=2166136261u;
  for(unsigned i=0;i<f.count;i++){
   String v=f.fields[i].get();h=hashValue(h,v);
   if(v.length()>MAX_VALUE){result=TOO_LONG;break;}
   if(p==LOADING)strlcpy(d.value[i],v.c_str(),sizeof d.value[i]);
  }
  if(result==READY&&p==LOADING)d.fingerprint=h;
  if(result==READY&&p==SAVING){
   if(h!=d.fingerprint)result=CONFLICT;
   else if(!quiet())result=BUSY;
   else if(abandon.load()){discard();return;}
   else{
    d.code=500;
    Request req(d);
    handlers[d.form](req);
    result=d.code>=200&&d.code<300?SAVED:FAILED;
   }
  }
 }
 if(abandon.load()){discard();return;}
 phase.store(result);
}
void begin(){nvs_handle_t h;uint8_t v=0;if(nvs_open("mmdvm",NVS_READONLY,&h)==ESP_OK){nvs_get_u8(h,"w4b_lang",&v);nvs_close(h);}lang.store(v<3?v:0);}
uint8_t language(){return lang.load();}
bool setLanguage(uint8_t v){if(v>2)return false;if(v==lang.load())return true;nvs_handle_t h;if(nvs_open("mmdvm",NVS_READWRITE,&h)!=ESP_OK)return false;bool ok=nvs_set_u8(h,"w4b_lang",v)==ESP_OK&&nvs_commit(h)==ESP_OK;nvs_close(h);if(ok)lang.store(v);return ok;}
}
