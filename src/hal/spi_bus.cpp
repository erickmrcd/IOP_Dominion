#include "hal/spi_bus.h"

#include <Arduino.h>

#include "config/hardware_config.h"
#include "config/pinout_config.h"

namespace iop {

void SpiBus::begin() {
  pinMode(config::pinout::kDisplayCsPin, OUTPUT);
  pinMode(config::pinout::kLoRaCsPin, OUTPUT);

  setChipSelectsHigh();
  SPI.begin(config::pinout::kSpiSckPin, config::pinout::kSpiMisoPin,
            config::pinout::kSpiMosiPin);
  initialized_ = true;
  active_device_ = SpiDevice::None;
}

bool SpiBus::available() const {
  return initialized_;
}

void SpiBus::prepare(const SpiDevice device) {
  setChipSelectsHigh();
  active_device_ = device;
}

void SpiBus::release() {
  setChipSelectsHigh();
  active_device_ = SpiDevice::None;
}

bool SpiBus::smokeTest() {
  if (!initialized_) {
    return false;
  }

  SPI.beginTransaction(SPISettings(config::hardware::kDisplaySpiHz, MSBFIRST, SPI_MODE0));
  setChipSelectLevel(SpiDevice::Display, LOW);
  SPI.transfer(0x00);
  delayMicroseconds(4);
  setChipSelectLevel(SpiDevice::Display, HIGH);
  SPI.endTransaction();

  SPI.beginTransaction(SPISettings(config::hardware::kLoRaSpiHz, MSBFIRST, SPI_MODE0));
  setChipSelectLevel(SpiDevice::LoRa, LOW);
  SPI.transfer(0x00);
  delayMicroseconds(4);
  setChipSelectLevel(SpiDevice::LoRa, HIGH);
  SPI.endTransaction();

  active_device_ = SpiDevice::None;
  return true;
}

SPIClass& SpiBus::raw() {
  return SPI;
}

SpiDevice SpiBus::activeDevice() const {
  return active_device_;
}

void SpiBus::setChipSelectsHigh() const {
  digitalWrite(config::pinout::kDisplayCsPin, HIGH);
  digitalWrite(config::pinout::kLoRaCsPin, HIGH);
}

void SpiBus::setChipSelectLevel(const SpiDevice device, const uint8_t level) const {
  switch (device) {
    case SpiDevice::Display:
      digitalWrite(config::pinout::kDisplayCsPin, level);
      break;
    case SpiDevice::LoRa:
      digitalWrite(config::pinout::kLoRaCsPin, level);
      break;
    case SpiDevice::None:
      break;
  }
}

}  // namespace iop
