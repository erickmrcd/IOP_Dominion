#pragma once

#include <stdint.h>

namespace iop::config::pinout {

// Pinout provisional hasta validacion fisica del lote final.
// SPI compartido por LCD12864-06D ST7565R y RA-02 SX1278.
constexpr uint8_t kSpiSckPin = 18;
constexpr uint8_t kSpiMisoPin = 19;
constexpr uint8_t kSpiMosiPin = 23;

constexpr uint8_t kDisplayCsPin = 13;
constexpr uint8_t kDisplayResetPin = 16;
constexpr uint8_t kDisplayDcPin = 17;

constexpr uint8_t kLoRaCsPin = 14;
constexpr uint8_t kLoRaResetPin = 27;
constexpr uint8_t kLoRaDio0Pin = 26;

constexpr uint8_t kBlueButtonPin = 32;
constexpr uint8_t kRedButtonPin = 33;

constexpr uint8_t kOutputLedBluePin = 21;
constexpr uint8_t kOutputLedRedPin = 22;
constexpr uint8_t kOutputBuzzerPin = 25;

// Salidas reservadas para futuras tiras LED o iluminacion de pulsadores.
constexpr uint8_t kOutputReservedBlueButtonPin = 4;
constexpr uint8_t kOutputReservedRedButtonPin = 2;
constexpr uint8_t kOutputReservedBlueAreaPin = 5;
constexpr uint8_t kOutputReservedRedAreaPin = 15;

}  // namespace iop::config::pinout
