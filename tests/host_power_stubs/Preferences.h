#pragma once
#include <cstring>
#include <vector>
#include <cassert>
extern std::vector<uint8_t> prefBytes;
extern unsigned prefWrites;
struct Preferences {
 bool begin(const char* n,bool=false){assert(!strcmp(n,"mmdvm"));return true;}
 void end(){}
 size_t getBytesLength(const char* k){assert(!strcmp(k,"w4b_power"));return prefBytes.size();}
 size_t getBytes(const char*k,void* p,size_t n){if(getBytesLength(k)!=n)return 0;memcpy(p,prefBytes.data(),n);return n;}
 size_t putBytes(const char*k,const void*p,size_t n){assert(!strcmp(k,"w4b_power"));auto b=static_cast<const uint8_t*>(p);prefBytes.assign(b,b+n);++prefWrites;return n;}
};
