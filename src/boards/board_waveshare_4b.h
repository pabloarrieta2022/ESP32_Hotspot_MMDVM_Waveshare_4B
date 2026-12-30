/*
 * ESP32 MMDVM Hotspot
 * Copyright (c) 2025-2026 PD2EMC and PD8JO
 *
 * Amateur Radio Non-Commercial License: free for licensed radio amateurs,
 * no commercial use without the written consent of the authors.
 * See LICENSE in the project root:
 * https://github.com/javastraat/esp32_mmdvm_hotspot
 */

// Native Waveshare ESP32-S3-Touch-LCD-4B (H3 UART, no modem reset GPIO).
#pragma once
#include "src/boards/board_profile.h"

inline constexpr BoardProfile BOARD_PROFILE_WAVESHARE_4B = {
  "waveshare-4b", "Waveshare ESP32-S3-Touch-LCD-4B",
  BoardDisplay::RgbSt7701, false, false, false, false,
  -1, -1,
  47, 48, 0, 0, 0,
  -1, -1, -1, -1,
  -1, -1, -1, -1, -1, -1, 0,
  19, 20, -1, -1, -1,
  -1, -1, -1, -1,
  -1, 4, -1, -1, -1, -1, -1,
  {-1,-1,-1,-1,-1,-1,-1,-1},
  480, 480, 0, 0
};
