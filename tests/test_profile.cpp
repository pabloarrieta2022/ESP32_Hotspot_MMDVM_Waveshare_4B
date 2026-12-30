#include "src/boards/board.h"
#include "src/display/waveshare_pins.h"
static_assert(BOARD.display == BoardDisplay::RgbSt7701);
static_assert(BOARD.mmdvmRxPin == 19 && BOARD.mmdvmTxPin == 20);
static_assert(BOARD.mmdvmBootPin < 0 && BOARD.mmdvmResetPin < 0 && BOARD.mmdvmWakeupPin < 0);
static_assert(!BOARD.hasEthernet && !BOARD.hasSdCard && !BOARD.hasEncoder);
static_assert(BOARD.ledPin < 0 && BOARD.buttonPin < 0);
static_assert(W4B::BL == 4 && W4B::BL_ON == 0 && W4B::BL_OFF == 1);
static_assert(W4B::SDA == 47 && W4B::SCL == 48 && W4B::EXPANDER == 0x20);
constexpr int rgbPins[] = {W4B::DE,W4B::VSYNC,W4B::HSYNC,W4B::PCLK,W4B::R0,W4B::R1,W4B::R2,W4B::R3,W4B::R4,W4B::G0,W4B::G1,W4B::G2,W4B::G3,W4B::G4,W4B::G5,W4B::B0,W4B::B1,W4B::B2,W4B::B3,W4B::B4,W4B::SDA,W4B::SCL,W4B::BL};
constexpr bool uniquePins() {
  for (unsigned i=0;i<sizeof(rgbPins)/sizeof(int);i++) {
    if (rgbPins[i]==BOARD.mmdvmRxPin || rgbPins[i]==BOARD.mmdvmTxPin) return false;
    for (unsigned j=i+1;j<sizeof(rgbPins)/sizeof(int);j++) if (rgbPins[i]==rgbPins[j]) return false;
  }
  return true;
}
static_assert(uniquePins());
int main() { return 0; }
