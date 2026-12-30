#pragma once
#include <cstdint>
using nvs_handle_t=int;
#define ESP_OK 0
#define NVS_READONLY 0
#define NVS_READWRITE 1
inline uint8_t storedLanguage=0;
inline int nvs_open(const char*,int,nvs_handle_t*h){*h=1;return 0;}
inline int nvs_get_u8(int,const char*,uint8_t*v){*v=storedLanguage;return 0;}
inline int nvs_set_u8(int,const char*,uint8_t v){storedLanguage=v;return 0;}
inline int nvs_commit(int){return 0;}
inline void nvs_close(int){}
