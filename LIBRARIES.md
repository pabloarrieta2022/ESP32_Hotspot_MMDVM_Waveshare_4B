# Third-party library sources included for reproducible builds

The original project license covers its own firmware. Each dependency in lib/ retains its own license and author credits, and was retrieved from its public repository at the version shown. Nonessential examples/assets/docs were omitted; sources and license notices are retained.

| Library | Version / commit | Source |
|---|---|---|
| Adafruit GFX Library | 1.12.6 | https://github.com/adafruit/Adafruit-GFX-Library/tree/1.12.6 |
| Adafruit BusIO | 1.17.4 | https://github.com/adafruit/Adafruit_BusIO/tree/1.17.4 |
| Adafruit SSD1306 | 2.5.17 | https://github.com/adafruit/Adafruit_SSD1306/tree/2.5.17 |
| Adafruit SH110X | 2.1.13 | https://github.com/adafruit/Adafruit_SH110x/tree/2.1.13 |
| ArduinoJson | 7.4.3 | https://github.com/bblanchon/ArduinoJson/tree/v7.4.3 |
| PubSubClient | 2.8 | https://github.com/knolleary/pubsubclient/tree/v2.8 |
| Sqlite3Esp32 | 2.5 | https://github.com/siara-cc/esp32_arduino_sqlite3_lib/tree/2.5 |
| UniversalMesh | 0f2081c16a41f31d53bd9e672a2dcd9655408120 | https://github.com/johestephan/UniversalMesh |
| Espressif ES7210 driver (esp_codec_dev subset) | 1.5.2 / 74e6be93f007faa411dab985a2b7613725506790 | https://github.com/espressif/esp-adf/tree/74e6be93f007faa411dab985a2b7613725506790/components/esp_codec_dev |
| GFX Library for Arduino | 1.6.7 | https://github.com/moononournation/Arduino_GFX/tree/v1.6.7 |

PlatformIO, pioarduino ESP32 platform 55.03.38 and compiler toolchain are not vendored; they are downloaded by the first build. The OLED libraries are retained only for upstream API/link compatibility, and none of their hardware initialization is used in this port.

Map source: Natural Earth 1:50m Admin 0 countries (v5.1.2), public domain.
https://github.com/nvkelso/natural-earth-vector/blob/v5.1.2/geojson/ne_50m_admin_0_countries.geojson
Source GeoJSON (compressed) and generator are included; raster data derived from this dataset.
Arduino_GFX has one small local patch (RGB panel init graceful failure and fallback if bounce allocation fails).
FreeSans fonts are from the bundled Adafruit GFX Library.
