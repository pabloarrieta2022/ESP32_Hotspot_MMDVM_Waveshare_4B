#pragma once
#include "../host_admin_stubs/Arduino.h"
extern uint32_t testNow;
inline uint32_t millis(){return testNow;}
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(x) (void)(x)
#define portEXIT_CRITICAL(x) (void)(x)
inline uint32_t micros(){return testNow*1000;}
