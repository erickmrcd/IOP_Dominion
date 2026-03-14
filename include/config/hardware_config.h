#pragma once

#include <stdint.h>

namespace iop::config::hardware {

constexpr bool kNanoLogicIs5V = true;
constexpr bool kPeripheralsAre3V3 = true;
constexpr bool kSharedHardwareSpiBus = true;
constexpr bool kRequireExternalLevelShifting = true;
constexpr bool kRequireExternal3V3Supply = true;
constexpr bool kRequireMosfetDriversFor12VOutputs = true;

constexpr bool kInputsUsePullups = true;
constexpr bool kInputsActiveLow = true;
constexpr bool kOutputsActiveHigh = true;

constexpr uint32_t kLoRaFrequencyHz = 433000000UL;
constexpr uint32_t kDisplaySpiHz = 1000000UL;
constexpr uint32_t kLoRaSpiHz = 1000000UL;

constexpr uint8_t kDisplayContrast = 180;
constexpr bool kDisplayFlipMode = false;
constexpr bool kUseU8x8TextMode = true;

// TODO tecnico: validar que el LCD12864-06D real usa el perfil ST7565 elegido.
constexpr const char* kDisplayProfileName = "ST7565_64128N";

}  // namespace iop::config::hardware
