#pragma once

#include <stdint.h>

// Unico selector del constructor U8x8. 1=ERC12864, 2=64128N, 3=JLX12864.
// Perfil 3 confirmado con texto legible en un LCD12864-06D el 2026-10-09.
// Pendiente comprobar las otras unidades y estabilidad durante TX real.
#ifndef IOP_DISPLAY_PROFILE
#define IOP_DISPLAY_PROFILE 3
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

// Pulsadores GPIO36/39 a masa, con pull-ups externos de 10 kohm a 3.3 V.
// Son solo entrada y no admiten pull interno; validar polaridad en bancada.
constexpr InputPull kButton1Pull = InputPull::None;
constexpr InputPull kButton2Pull = InputPull::None;
constexpr Polarity kButton1Polarity = Polarity::ActiveLow;
constexpr Polarity kButton2Polarity = Polarity::ActiveLow;

// Columnas C1/C2 GPIO34/35: pull-ups externos de 10 kohm a 3.3 V.
// C3 GPIO32 usa pull-up interno. Se conduce una fila baja cada 5 ms.
// R2 GPIO33 queda en alta impedancia fuera de su lectura; validar en bancada.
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
