#pragma once
#include "Arduino.h"
#include <map>
#include <vector>
class Preferences {
 using Bytes=std::vector<uint8_t>;inline static std::map<std::string,Bytes> m;std::string ns;
 public:bool begin(const char*n,bool){ns=std::string(n)+"/";return true;}void end(){}
 size_t getBytesLength(const char*k){auto i=m.find(ns+k);return i==m.end()?0:i->second.size();}
 size_t getBytes(const char*k,void*p,size_t n){if(n!=getBytesLength(k))return 0;memcpy(p,m[ns+k].data(),n);return n;}
 size_t putBytes(const char*k,const void*p,size_t n){auto b=(const uint8_t*)p;m[ns+k]=Bytes(b,b+n);return n;}
 bool isKey(const char*k){return m.count(ns+k);}
 bool remove(const char*k){return m.erase(ns+k)>0;}
 bool getBool(const char*k,bool d){uint8_t v;return getBytes(k,&v,1)==1?bool(v):d;}
 uint16_t getUShort(const char*k,uint16_t d){uint16_t v;return getBytes(k,&v,2)==2?v:d;}
 size_t putBool(const char*k,bool v){uint8_t b=v;return putBytes(k,&b,1);}
 size_t putUShort(const char*k,uint16_t v){return putBytes(k,&v,2);}
 String getString(const char*k,const char*d){auto i=m.find(ns+k);if(i==m.end())return String(d);return String((const char*)i->second.data());}
 size_t putString(const char*k,const char*v){putBytes(k,v,strlen(v)+1);return strlen(v);}
};
