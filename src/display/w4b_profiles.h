#pragma once
#include <Arduino.h>
namespace W4BUI {
constexpr uint8_t PROFILE_COUNT=4;
bool profileLabel(uint8_t i,char*name,size_t cap,uint8_t*mode=nullptr);
bool captureProfile(uint8_t i,const char*name);
bool queueProfile(uint8_t i);
bool applyBootProfile();
void tickProfileRestart();
}
