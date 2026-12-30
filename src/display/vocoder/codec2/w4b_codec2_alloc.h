#pragma once
#if defined(ESP_PLATFORM)
#include <stdlib.h>
#include <esp_heap_caps.h>
static inline void *w4b_c2_malloc(size_t n){return heap_caps_malloc(n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);}
static inline void *w4b_c2_calloc(size_t n,size_t s){return heap_caps_calloc(n,s,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);}
#define malloc(n) w4b_c2_malloc(n)
#define calloc(n,s) w4b_c2_calloc(n,s)
#endif
