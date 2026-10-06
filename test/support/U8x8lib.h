#pragma once

#include <stdint.h>

// Solo tipos para enlazar SelfTest con un DisplayManager simulado en PC.
class U8X8 {};
class FakeDisplayDriver : public U8X8 {
 public:
  FakeDisplayDriver(uint8_t = 0, uint8_t = 0, uint8_t = 0) {}
};
using U8X8_ST7565_ERC12864_4W_HW_SPI = FakeDisplayDriver;
using U8X8_ST7565_64128N_4W_HW_SPI = FakeDisplayDriver;
using U8X8_ST7565_JLX12864_4W_HW_SPI = FakeDisplayDriver;
