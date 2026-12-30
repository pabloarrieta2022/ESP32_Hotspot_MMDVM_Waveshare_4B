#pragma once
#include <cstdint>
inline uint32_t esp_random(){static uint32_t i=1234;return ++i;}
