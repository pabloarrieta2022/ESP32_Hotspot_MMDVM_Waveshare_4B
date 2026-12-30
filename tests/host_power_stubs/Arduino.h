#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
using String=std::string;
using portMUX_TYPE=int;
#define portMUX_INITIALIZER_UNLOCKED 0
inline void portENTER_CRITICAL(portMUX_TYPE*){}
inline void portEXIT_CRITICAL(portMUX_TYPE*){}
extern uint32_t mockMillis;
inline uint32_t millis(){return mockMillis;}
