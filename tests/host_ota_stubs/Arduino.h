#pragma once
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <string>
#include <cstring>
#include <cstdlib>
class String: public std::string{
public:
 using std::string::string;
 using std::string::operator=;
 String()=default;
 String(const std::string&s):std::string(s){}
 String(int n):std::string(std::to_string(n)){}
 String(unsigned n):std::string(std::to_string(n)){}
 size_t length()const{return size();}
};
inline void taskYIELD(){}
#define HIGH 1
#define LOW 0
uint32_t millis();
