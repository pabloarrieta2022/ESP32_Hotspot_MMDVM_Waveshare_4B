// Dedicated Waveshare 4B port; no fallback hardware.
#pragma once
#ifndef BOARD_WAVESHARE_4B
#error "Build only with the waveshare-4b PlatformIO environment"
#endif
#include "src/boards/board_waveshare_4b.h"
inline constexpr const BoardProfile& BOARD = BOARD_PROFILE_WAVESHARE_4B;
// BOARD_HAS_TFT refers exclusively to the upstream ST7789 backend.
#define BOARD_HAS_TFT 0
#define BOARD_HAS_RGB_TOUCH 1
