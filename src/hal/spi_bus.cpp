#include "hal/spi_bus.h"

#include <Arduino.h>

#include "config/hardware_config.h"
#include "config/pinout_config.h"

namespace iop {

void SpiBus::begin() {
  if (initialized_) return;
  digitalWrite(config::pinout::PIN_LCD_CS, HIGH);
  digitalWrite(config::pinout::PIN_LORA_CS, HIGH);
  pinMode(config::pinout::PIN_LCD_CS, OUTPUT);
  pinMode(config::pinout::PIN_LORA_CS, OUTPUT);

  setChipSelectsHigh();
  // La version ESP32 de SPIClass::begin() retorna si el bus ya existe.
  // U8x8 y LoRa llaman begin() internamente, pero no reconfiguran estos pines.
  SPI.begin(config::pinout::PIN_SPI_SCK, config::pinout::PIN_SPI_MISO,
            config::pinout::PIN_SPI_MOSI);
  initialized_ = true;
  active_device_ = SpiDevice::None;
}

bool SpiBus::available() const {
  return initialized_;
}

void SpiBus::prepare(const SpiDevice device) {
  if (!initialized_) return;
  setChipSelectsHigh();
  active_device_ = device;
}

void SpiBus::release() {
  setChipSelectsHigh();
  active_device_ = SpiDevice::None;
}

bool SpiBus::smokeTest() {
  if (!initialized_) return false;
  release();
  return true;  // Comprueba inicializacion local, no continuidad electrica.
}

SPIClass& SpiBus::raw() {
  return SPI;
}

SpiDevice SpiBus::activeDevice() const {
  return active_device_;
}

void SpiBus::setChipSelectsHigh() const {
  digitalWrite(config::pinout::PIN_LCD_CS, HIGH);
  digitalWrite(config::pinout::PIN_LORA_CS, HIGH);
}

void SpiBus::setChipSelectLevel(const SpiDevice device, const uint8_t level) const {
  switch (device) {
    case SpiDevice::Display:
      digitalWrite(config::pinout::PIN_LCD_CS, level);
      break;
    case SpiDevice::LoRa:
      digitalWrite(config::pinout::PIN_LORA_CS, level);
      break;
    case SpiDevice::None:
      break;
  }
}

}  // namespace iop
