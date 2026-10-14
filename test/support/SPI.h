#pragma once

#include <stdint.h>

class SPIClass {
 public:
  void begin(int8_t sck, int8_t miso, int8_t mosi) {
    ++begin_count;
    sck_pin = sck;
    miso_pin = miso;
    mosi_pin = mosi;
  }
  unsigned begin_count = 0;
  int8_t sck_pin = -1;
  int8_t miso_pin = -1;
  int8_t mosi_pin = -1;
};
inline SPIClass SPI;
