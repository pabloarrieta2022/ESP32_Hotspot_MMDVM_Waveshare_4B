#pragma once
#include <cstdlib>
#define MALLOC_CAP_SPIRAM 1
#define MALLOC_CAP_8BIT 2
inline bool failAlloc=false;
inline void* heap_caps_calloc(size_t n,size_t sz,int){return failAlloc?nullptr:calloc(n,sz);}
inline void heap_caps_free(void*p){free(p);}

inline void* heap_caps_malloc(size_t n,int){return failAlloc?nullptr:malloc(n);}
