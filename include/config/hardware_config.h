#pragma once

#include <stdint.h>

namespace iop::config::hardware {

constexpr bool kEsp32LogicIs3V3 = true;
constexpr bool kDisplayIs3V3 = true;
constexpr bool kLoRaIs3V3 = true;
constexpr bool kSharedHardwareSpiBus = true;
constexpr bool kMainPowerIsLipo3S = false;
constexpr bool kRequireBuckConverterForLogicRail = false;
constexpr bool kRequireExternal3V3Supply = true;
constexpr bool kRequireExternalMosfetDrivers = true;
constexpr bool kDirectBatteryToEsp32AllowedWithoutValidation = false;
constexpr bool kTouchPrimaryInput = true;
constexpr bool kPhysicalPanelProfileValidated = false;

constexpr bool kInputsUsePullups = true;
constexpr bool kInputsActiveLow = true;
constexpr bool kOutputsActiveHigh = true;

constexpr uint32_t kMainBatteryNominalMv = 5000UL;
constexpr uint32_t kMainBatteryMaxChargedMv = 5000UL;
constexpr uint32_t kLogicRailTargetMv = 3300UL;

constexpr uint32_t kDisplaySpiHz = 2000000UL;
constexpr uint32_t kLoRaSpiHz = 4000000UL;

constexpr uint8_t kDisplayContrast = 180;
constexpr bool kDisplayFlipMode = false;
constexpr bool kUseU8x8TextMode = false;

constexpr uint32_t kLoRaSignalBandwidthHz = 125000UL;
constexpr uint8_t kLoRaSpreadingFactor = 9;
constexpr uint8_t kLoRaCodingRateDenominator = 5;

// Perfil HMI provisional. La rama no fija aun panel ni interfaz fisica definitivos.
constexpr const char* kPreferredDisplayProfile = "HMI_STUB";

}  // namespace iop::config::hardware
