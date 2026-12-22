#include "src/services/w4b_message_wire.h"
#include <cassert>
#include <cstdio>
using namespace W4BMsg;
int main(){
 Wire w{};w.id=0xa1b2c3d4;strcpy(w.from,"W4B-123456");strcpy(w.text,"Hola | Rosario");
 char buf[MSG_WIRE_MAX];assert(encode(buf,sizeof(buf),w));Wire v{};assert(decode((const uint8_t*)buf,strlen(buf),v));assert(!v.ack&&v.id==w.id&&!strcmp(w.text,v.text)&&!strcmp(w.from,v.from));
 w.ack=true;strcpy(w.from,"A");assert(encode(buf,sizeof(buf),w));assert(decode((const uint8_t*)buf,strlen(buf),v)&&v.ack);
 assert(!nameOK("bad/#")&&!nameOK("node+")&&!nameOK("")&&!textOK("\n")&&!textOK(""));
 auto bad=[&](const char*s){return !decode((const uint8_t*)s,strlen(s),v);};
 assert(bad("A1|a|00000000")&&bad("A1|a|a1b2c3d4|x")&&bad("M1|a|zzzzzzzz|hi")&&bad("M1|a|a1b2c3d4|")&&bad("M1|a|a1b2c3d4|bad\n")&&bad("M1|x/#|a1b2c3d4|hi"));
 w.ack=false;strcpy(w.from,"0123456789abcdef");memset(w.text,'x',MSG_TEXT_MAX);w.text[MSG_TEXT_MAX]=0;assert(encode(buf,sizeof(buf),w));assert(decode((const uint8_t*)buf,strlen(buf),v)&&strlen(v.text)==MSG_TEXT_MAX);assert(!encode(buf,10,w));
 puts("PASS: bounded messages and ACK, max lengths, delimiter, forbidden topics/control bytes");
}
