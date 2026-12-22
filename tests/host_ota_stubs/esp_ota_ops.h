#pragma once
#include <Arduino.h>
using esp_err_t=int;using esp_ota_handle_t=uint32_t;
#define ESP_OK 0
#define OTA_WITH_SEQUENTIAL_WRITES 0xfffffffe
#define ESP_PARTITION_TYPE_APP 0
#define ESP_PARTITION_SUBTYPE_APP_OTA_0 0x10
#define ESP_PARTITION_SUBTYPE_APP_OTA_1 0x11
struct esp_partition_t {int type,subtype;uint32_t address,size;const char*label;};
esp_err_t esp_ota_begin(const esp_partition_t*,size_t,esp_ota_handle_t*);
esp_err_t esp_ota_write(esp_ota_handle_t,const void*,size_t);
esp_err_t esp_ota_end(esp_ota_handle_t);
esp_err_t esp_ota_abort(esp_ota_handle_t);
const esp_partition_t* esp_ota_get_running_partition();
const esp_partition_t* esp_ota_get_next_update_partition(const esp_partition_t*);
esp_err_t esp_ota_set_boot_partition(const esp_partition_t*);
esp_err_t esp_partition_read(const esp_partition_t*,size_t,void*,size_t);
inline const char* esp_err_to_name(int){return "mock";}
