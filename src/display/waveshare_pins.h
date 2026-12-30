// Waveshare ESP32-S3-Touch-LCD-4B: per official hardware/pin-audit.md.
#pragma once
namespace W4B {
constexpr int SDA = 47, SCL = 48, EXPANDER = 0x20;
constexpr int LCD_RST = 7, LCD_CS = 0, LCD_SCK = 2, LCD_SDA = 1;
constexpr int TOUCH_RST = 5, TOUCH_INT = 6;
constexpr int DE = 17, VSYNC = 3, HSYNC = 46, PCLK = 9;
constexpr int R0 = 10, R1 = 11, R2 = 12, R3 = 13, R4 = 14;
constexpr int G0 = 21, G1 = 8, G2 = 18, G3 = 45, G4 = 38, G5 = 39;
constexpr int B0 = 40, B1 = 41, B2 = 42, B3 = 2, B4 = 1;
constexpr int BL = 4;
// User's board: illumination active LOW. Set HIGH while the panel is starting.
constexpr int BL_ON = 0, BL_OFF = 1;
constexpr int WIDTH = 480, HEIGHT = 480;
}
