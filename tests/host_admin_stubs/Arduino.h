// Minimal Arduino String implementation for exercising the actual web builders
// on a host; not linked into the ESP32 target.
#pragma once
#include <string>
#include <cstdio>
#include <cstring>
#include <type_traits>
#include <cstdint>
#define PROGMEM
class String {
 std::string s;
public:
 String()=default;
 String(const char* p):s(p?p:""){}
 String(char c):s(1,c){}
 String(unsigned v,int base){char b[32];if(base==16)snprintf(b,sizeof b,"%x",v);else snprintf(b,sizeof b,"%u",v);s=b;}
 template<class T,typename std::enable_if<std::is_arithmetic<T>::value,int>::type=0> String(T v):s(std::to_string(v)){}
 bool equalsIgnoreCase(const char* p)const{return strcasecmp(s.c_str(),p)==0;}
 size_t length()const{return s.length();}
 const char* c_str()const{return s.c_str();}
 char operator[](size_t n)const{return s[n];}
 void reserve(size_t n){s.reserve(n);}
 void concat(const char* p,size_t n){s.append(p,n);}
 String& operator+=(const String& a){s+=a.s;return *this;}
 String& operator+=(char a){s+=a;return *this;}
 bool operator==(const String& a)const{return s==a.s;}
 bool operator!=(const String& a)const{return s!=a.s;}
 friend String operator+(String a,const String& b){return a+=b;}
};
#include <cstdlib>
#include <cstdio>
// glibc >= 2.38 already provides strlcpy; do not redeclare it.
#if defined(__GLIBC_PREREQ)
# if !__GLIBC_PREREQ(2, 38)
#  define W4B_HOST_STRLCPY_FALLBACK
# endif
#else
# define W4B_HOST_STRLCPY_FALLBACK
#endif
#ifdef W4B_HOST_STRLCPY_FALLBACK
inline size_t strlcpy(char *d,const char*s,size_t cap){size_t n=strlen(s);if(cap){size_t z=n<cap-1?n:cap-1;memcpy(d,s,z);d[z]=0;}return n;}
# undef W4B_HOST_STRLCPY_FALLBACK
#endif
using TaskHandle_t=void*;
using QueueHandle_t=void*;
using portMUX_TYPE=int;
#define HEX 16
