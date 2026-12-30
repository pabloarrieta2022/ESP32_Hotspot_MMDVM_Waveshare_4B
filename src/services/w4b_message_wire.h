#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
// Bounded ASCII wire protocol. No dynamic allocations, commands or radio frames.
namespace W4BMsg {
constexpr size_t MSG_NAME_MAX=16,MSG_TEXT_MAX=120, MSG_WIRE_MAX=160;
inline bool nameOK(const char*s){if(!s)return false;size_t n=0;for(;*s;s++,n++)if(n>=MSG_NAME_MAX||!((*s>='A'&&*s<='Z')||(*s>='a'&&*s<='z')||(*s>='0'&&*s<='9')||*s=='-'||*s=='_'))return false;return n>0;}
inline bool textOK(const char*s){if(!s)return false;size_t n=0;for(;*s;s++,n++)if(n>=MSG_TEXT_MAX||static_cast<unsigned char>(*s)<32||static_cast<unsigned char>(*s)>126)return false;return n>0;}
struct Wire {bool ack;uint32_t id;char from[MSG_NAME_MAX+1],text[MSG_TEXT_MAX+1];};
inline bool decode(const uint8_t* data,size_t n,Wire& w){
 if(!data||n<13||n>=MSG_WIRE_MAX||data[1]!='1'||data[2]!='|'||(data[0]!='M'&&data[0]!='A'))return false;
 memset(&w,0,sizeof(w));w.ack=data[0]=='A';size_t p=3,k=0;
 while(p<n&&data[p]!='|'&&k<MSG_NAME_MAX){if(!data[p])return false;w.from[k++]=char(data[p++]);}
 if(p>=n||data[p++]!='|'||!nameOK(w.from)||p+8>n)return false;
 for(unsigned i=0;i<8;i++){unsigned c=data[p++];unsigned v=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:16;if(v>15)return false;w.id=(w.id<<4)|v;}
 if(!w.id)return false;
 if(w.ack)return p==n;
 if(p>=n||data[p++]!='|'||n-p>MSG_TEXT_MAX||p==n)return false;
 for(k=0;p<n;k++,p++){uint8_t c=data[p];if(c<32||c>126)return false;w.text[k]=char(c);}
 return textOK(w.text);
}
inline bool encode(char* out,size_t cap,const Wire& w){if(!nameOK(w.from)||!w.id||(!w.ack&&!textOK(w.text)))return false;int n=w.ack?snprintf(out,cap,"A1|%s|%08lx",w.from,(unsigned long)w.id):snprintf(out,cap,"M1|%s|%08lx|%s",w.from,(unsigned long)w.id,w.text);return n>0&&size_t(n)<cap;}
}
