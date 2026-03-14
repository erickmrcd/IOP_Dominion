#pragma once

#include <Arduino.h>
#include <stdint.h>

namespace iop::config::pinout {

// Pinout provisional. Debe validarse en hardware real antes de cableado final.
constexpr uint8_t kSpiMosiPin = 11;
constexpr uint8_t kSpiMisoPin = 12;
constexpr uint8_t kSpiSckPin = 13;

constexpr uint8_t kLoRaDio0Pin = 2;
constexpr uint8_t kBlueButtonPin = 3;
constexpr uint8_t kRedButtonPin = 4;
constexpr uint8_t kBlueButtonLightPin = 5;
constexpr uint8_t kLoRaResetPin = 6;
constexpr uint8_t kDisplayResetPin = 7;
constexpr uint8_t kDisplayDcPin = 8;
constexpr uint8_t kLoRaCsPin = 9;
constexpr uint8_t kDisplayCsPin = 10;

constexpr uint8_t kBlueStripPin = A0;
constexpr uint8_t kRedStripPin = A1;
constexpr uint8_t kBuzzerPin = A2;
constexpr uint8_t kRedButtonLightPin = A3;

}  // namespace iop::config::pinout
