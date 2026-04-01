#pragma once

#include <stdint.h>

namespace iop::config::pinout {

// Pinout provisional para la rama del nodo organizador con ESP32-S3.
// La HMI final puede usar otro bus; aqui se deja una reserva compatible con un modulo externo por SPI.
constexpr uint8_t kSpiSckPin = 12;
constexpr uint8_t kSpiMisoPin = 13;
constexpr uint8_t kSpiMosiPin = 11;

constexpr uint8_t kDisplayCsPin = 10;
constexpr uint8_t kDisplayResetPin = 18;
constexpr uint8_t kDisplayDcPin = 17;

constexpr uint8_t kLoRaCsPin = 9;
constexpr uint8_t kLoRaResetPin = 8;
constexpr uint8_t kLoRaDio0Pin = 14;

constexpr uint8_t kTouchI2cSdaPin = 6;
constexpr uint8_t kTouchI2cSclPin = 7;
constexpr uint8_t kTouchIntPin = 15;
constexpr uint8_t kTouchResetPin = 16;

// Pines heredados solo como reserva; el organizador no depende de botones ni salidas de captura.
constexpr uint8_t kBlueButtonPin = 3;
constexpr uint8_t kRedButtonPin = 4;
constexpr uint8_t kOutputLedBluePin = 38;
constexpr uint8_t kOutputLedRedPin = 39;
constexpr uint8_t kOutputBuzzerPin = 40;
constexpr uint8_t kOutputReservedBlueButtonPin = 33;
constexpr uint8_t kOutputReservedRedButtonPin = 34;
constexpr uint8_t kOutputReservedBlueAreaPin = 35;
constexpr uint8_t kOutputReservedRedAreaPin = 36;

}  // namespace iop::config::pinout
