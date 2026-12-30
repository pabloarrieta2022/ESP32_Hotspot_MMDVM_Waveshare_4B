# Espressif ES7210 (esp_codec_dev component 1.5.2)

Unmodified subset from Espressif ESP-ADF, branch release/v2.x, commit 74e6be93f007faa411dab985a2b7613725506790.
https://github.com/espressif/esp-adf/tree/74e6be93f007faa411dab985a2b7613725506790/components/esp_codec_dev

The bundled component metadata specifies version 1.5.2; the upstream header still contains the internal macro ESP_CODEC_DEV_VERSION "1.3.1". Neither is modified.
The necessary headers and two C implementation files were copied unchanged; directories flattened under src/ for PlatformIO, with local library.json. Arduino Wire integration is in src/display/w4b_local_hw.cpp, outside this library. No ADF audio pipeline or second I2C driver is included.
Copyright Espressif Systems (Shanghai) CO LTD. Apache-2.0, see LICENSE.
