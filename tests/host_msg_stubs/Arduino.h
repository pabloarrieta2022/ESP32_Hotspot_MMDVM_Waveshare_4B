#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <algorithm>
struct String:std::string {using std::string::string;String(std::string s):std::string(s){}};
// glibc >= 2.38 already provides strlcpy; do not redeclare it.
#if defined(__GLIBC_PREREQ)
# if !__GLIBC_PREREQ(2, 38)
#  define W4B_HOST_STRLCPY_FALLBACK
# endif
#else
# define W4B_HOST_STRLCPY_FALLBACK
#endif
#ifdef W4B_HOST_STRLCPY_FALLBACK
inline size_t strlcpy(char* d,const char* s,size_t n){size_t z=strlen(s);if(n){memcpy(d,s,std::min(n-1,z));d[std::min(n-1,z)]=0;}return z;}
# undef W4B_HOST_STRLCPY_FALLBACK
#endif
inline uint32_t clockMs=1000;inline uint32_t millis(){return clockMs;}
struct {uint64_t getEfuseMac(){return 0xabcdef;}} inline ESP;
using portMUX_TYPE=int;
#define portMUX_INITIALIZER_UNLOCKED 0
inline void portENTER_CRITICAL(portMUX_TYPE*){}
inline void portEXIT_CRITICAL(portMUX_TYPE*){}
