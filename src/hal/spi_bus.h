#pragma once

#include <SPI.h>
#include <stdint.h>

namespace iop {

enum class SpiDevice : uint8_t {
  None = 0,
  Display = 1,
  LoRa = 2,
};

class SpiBus {
 public:
  void begin();
  bool available() const;
  void prepare(SpiDevice device);
  void release();
  bool smokeTest();
  SPIClass& raw();
  SpiDevice activeDevice() const;

 private:
  void setChipSelectsHigh() const;
  void setChipSelectLevel(SpiDevice device, uint8_t level) const;

  bool initialized_ = false;
  SpiDevice active_device_ = SpiDevice::None;
};

}  // namespace iop
