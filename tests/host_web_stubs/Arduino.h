// Minimal Arduino String implementation for exercising the actual web builders
// on a host; not linked into the ESP32 target.
#pragma once
#include <string>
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
 template<class T,typename std::enable_if<std::is_arithmetic<T>::value,int>::type=0> String(T v):s(std::to_string(v)){}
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
