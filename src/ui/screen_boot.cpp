#include "ui/screen_boot.h"

namespace iop {

namespace {

void writeOrBlank(U8X8& display, const uint8_t row, const char* text) {
  display.drawString(0, row, "                ");
  if (text != nullptr) {
    display.drawString(0, row, text);
  }
}

}  // namespace

void renderBootScreen(U8X8& display, const char* title, const char* line1, const char* line2) {
  display.clearDisplay();
  writeOrBlank(display, 0, title != nullptr ? title : "IOP DOMINION");
  writeOrBlank(display, 2, line1);
  writeOrBlank(display, 3, line2);
  writeOrBlank(display, 6, "ESP32 LCD LORA");
  writeOrBlank(display, 7, "BENCH READY");
}

}  // namespace iop
