#pragma once
#include "src/display/w4b_power_model.h"
namespace W4BPower {
struct Status {Raw raw; Calibration cal; bool fresh; int mv, percent;};
void begin(); // Existing LCD task, after shared Wire initialization
void poll();  // Existing LCD task, never called from web or a new worker
Status status(); // Cached snapshot; no I2C
bool save(const Calibration& c); // explicit user action only, NVS guard
}
