#pragma once

#include <Arduino.h>
#include <stdint.h>

namespace iop::config::hardware {

// Pinout provisional. TODO tecnico: validar con el hardware final,
// el modulo LoRa exacto y la etapa de potencia de 12V.
constexpr uint8_t kBlueButtonPin = 2;
constexpr uint8_t kRedButtonPin = 3;
constexpr uint8_t kBlueButtonLightPin = 4;
constexpr uint8_t kRedButtonLightPin = 5;
constexpr uint8_t kBlueStripPin = 6;
constexpr uint8_t kRedStripPin = 7;
constexpr uint8_t kBuzzerPin = 8;

constexpr uint8_t kLoRaSsPin = 9;
constexpr uint8_t kLoRaResetPin = 10;
constexpr uint8_t kLoRaDio0Pin = A0;
constexpr uint32_t kLoRaFrequencyHz = 433000000UL;

constexpr uint8_t kPrimaryDisplayAddress = 0x27;
constexpr uint8_t kSecondaryDisplayAddress = 0x26;

constexpr bool kInputsUsePullups = true;
constexpr bool kInputsActiveLow = true;
constexpr bool kOutputsActiveHigh = true;

}  // namespace iop::config::hardware
