#pragma once

#include <stdint.h>

// Unico selector del constructor U8x8. 1=ERC12864, 2=64128N, 3=JLX12864.
// El perfil 1 aun requiere confirmacion visual con el LCD12864-06D montado.
#ifndef IOP_DISPLAY_PROFILE
#define IOP_DISPLAY_PROFILE 1
#endif

namespace iop::config::hardware {

constexpr bool kEsp32LogicIs3V3 = true;
constexpr bool kDisplayIs3V3 = true;
constexpr bool kLoRaIs3V3 = true;
constexpr bool kSharedHardwareSpiBus = true;
constexpr bool kMainPowerIsLipo3S = true;
constexpr bool kRequireBuckConverterForLogicRail = true;
constexpr bool kRequireExternal3V3Supply = true;
constexpr bool kRequireExternalMosfetDrivers = true;
constexpr bool kDirectBatteryToEsp32AllowedWithoutValidation = false;

enum class InputPull : uint8_t { None, Up, Down };
enum class Polarity : uint8_t { ActiveHigh, ActiveLow };

// Hipotesis inicial para pulsadores cableados a masa; validar en el montaje.
constexpr InputPull kButton1Pull = InputPull::Up;
constexpr InputPull kButton2Pull = InputPull::Up;
constexpr Polarity kButton1Polarity = Polarity::ActiveLow;
constexpr Polarity kButton2Polarity = Polarity::ActiveLow;

// Las filas 34/35/36/39 son solo entrada y NO admiten pull interno.
// Se requieren resistencias externas de pull-up en cada fila para este escaneo.
constexpr uint32_t kKeypadDebounceMs = 30;

// Hipotesis inicial de driver activo alto; confirmar antes de conectar cargas.
constexpr Polarity kLightGroup1Polarity = Polarity::ActiveHigh;
constexpr Polarity kLightGroup2Polarity = Polarity::ActiveHigh;
constexpr Polarity kBuzzer1Polarity = Polarity::ActiveHigh;
constexpr Polarity kBuzzer2Polarity = Polarity::ActiveHigh;

constexpr uint8_t outputLevel(bool enabled, Polarity polarity) {
  return (enabled == (polarity == Polarity::ActiveHigh)) ? 1U : 0U;
}

constexpr uint32_t kMainBatteryNominalMv = 11100UL;
constexpr uint32_t kMainBatteryMaxChargedMv = 12600UL;
constexpr uint32_t kLogicRailTargetMv = 3300UL;

constexpr uint32_t kDisplaySpiHz = 2000000UL;
constexpr uint32_t kLoRaSpiHz = 4000000UL;

constexpr uint8_t kDisplayContrast = 180;
constexpr bool kDisplayFlipMode = false;
constexpr bool kUseU8x8TextMode = true;

constexpr uint32_t kLoRaSignalBandwidthHz = 125000UL;
constexpr uint8_t kLoRaSpreadingFactor = 9;
constexpr uint8_t kLoRaCodingRateDenominator = 5;

}  // namespace iop::config::hardware
