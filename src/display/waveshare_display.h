#pragma once
// Starts the Waveshare-native RGB task. Web and modem remain usable if the LCD fails.
void initWaveshareDisplay();

void requestWaveshareLcdRepair();

bool waveshareDisplayReady();
// OTA owner has already reserved the session. Wait for LCD task acknowledgement before flash writes.
bool waveshareWaitForOtaQuiet();

#include <stdint.h>
bool waveshareCanRestart();
bool requestWaveshareLcdClock(uint8_t mhz);
bool confirmWaveshareLcdClock();
uint8_t waveshareLcdClockMHz();
uint32_t waveshareLcdMeasuredKHz();
uint8_t waveshareLcdBounceLines();
uint32_t waveshareLcdRepairs();
uint32_t waveshareLcdTrialSeconds();
const char* waveshareLcdStatus();

#include "src/display/w4b_screen_scope.h"
W4BScreen::Status waveshareScreenStatus();
