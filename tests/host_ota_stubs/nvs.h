#pragma once
#include "esp_ota_ops.h"
using nvs_handle_t=int;
#define NVS_READONLY 0
#define NVS_READWRITE 1
inline int nvs_open(const char*,int,int*){return 1;}
inline int nvs_get_u8(int,const char*,uint8_t*){return 1;}
inline int nvs_get_str(int,const char*,char*,size_t*){return 1;}
inline int nvs_set_str(int,const char*,const char*){return 1;}
inline int nvs_set_u8(int,const char*,uint8_t){return 1;}
inline int nvs_commit(int){return 1;}
inline void nvs_close(int){}
