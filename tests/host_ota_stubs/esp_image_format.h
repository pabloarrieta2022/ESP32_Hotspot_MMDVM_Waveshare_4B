#pragma once
#include "esp_ota_ops.h"
#define ESP_IMAGE_HEADER_MAGIC 0xe9
#define ESP_CHIP_ID_ESP32S3 9
#define ESP_IMAGE_MAX_SEGMENTS 16
#define ESP_IMAGE_VERIFY 0
struct __attribute__((packed)) esp_image_header_t{uint8_t magic,segment_count,unused[10];uint16_t chip_id;uint8_t tail[9],hash_appended;};
struct esp_image_segment_header_t{uint32_t addr,data_len;};
struct esp_partition_pos_t{uint32_t offset,size;};
struct esp_image_metadata_t{esp_image_header_t image;esp_image_segment_header_t segments[16];uint32_t segment_data[16];uint32_t image_len;};
esp_err_t esp_image_verify(int,const esp_partition_pos_t*,esp_image_metadata_t*);
