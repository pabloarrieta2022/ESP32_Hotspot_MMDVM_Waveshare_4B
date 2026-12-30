#pragma once
#include "Arduino.h"
struct File { explicit operator bool()const{return false;} bool isDirectory()const{return false;} File openNextFile(){return {};} const char* name()const{return "";} void close(){} };
struct LittleFSClass { File open(const char*){return {};} };
extern LittleFSClass LittleFS;
