#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include "src/display/w4b_touch_forms.h"

namespace W4BAdmin {
struct L { const char *es,*en,*de; };
enum Kind:uint8_t { T,S,N,B,H,R }; // text, secret, decimal, boolean, hex
struct Field { const char* key; L label; Kind kind; int32_t lo,hi; String (*get)(); };
struct Form { const char* route; L label; const Field* fields; uint8_t count; };
extern const Form forms[FORM_COUNT];
constexpr unsigned MAX_FIELDS=9, MAX_VALUE=128;
enum State:uint8_t { CLOSED, LOADING, READY, SAVING, SAVED, FAILED, CONFLICT, BUSY, TOO_LONG, UNAVAILABLE };
struct Draft {
 char value[MAX_FIELDS][MAX_VALUE+1];
 uint32_t fingerprint;
 int16_t code;
 uint8_t form;
};
class Request {
 WebServer* web_;
 Draft* draft_;
public:
 explicit Request(WebServer &web):web_(&web),draft_(nullptr){}
 explicit Request(Draft &draft):web_(nullptr),draft_(&draft){}
 bool hasArg(const char* key);
 String arg(const char* key);
 void send(int code,const char* mime,const String &body);
};
using Handler=void(*)(Request&);
void bind(WebServer &web,const char* route,Handler callback);
void service(); // only in the existing web server task; never from display task
bool open(uint8_t form);
State state();
Draft* editable(); // only when READY/FAILED/BUSY; display task only
bool submit();
void close(); // cancel draft; pending writes may have already begun
bool validate(const Field &field,const char* value);
void begin();
uint8_t language();
bool setLanguage(uint8_t language);
inline const char* tr(L label){switch(language()){case 1:return label.en;case 2:return label.de;default:return label.es;}}
}
