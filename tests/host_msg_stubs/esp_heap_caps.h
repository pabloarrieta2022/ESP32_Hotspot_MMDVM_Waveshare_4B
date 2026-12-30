#pragma once
#include <cstdlib>
#define MALLOC_CAP_SPIRAM 1
#define MALLOC_CAP_8BIT 2
inline bool failPSRAM=false;inline void* heap_caps_calloc(size_t n,size_t s,int){return failPSRAM?nullptr:std::calloc(n,s);}
