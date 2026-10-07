#pragma once

#include <stddef.h>
#include <stdint.h>

#ifndef IOP_ENABLE_BLE
#define IOP_ENABLE_BLE 1
#endif
#ifndef IOP_ENABLE_BLE_CONFIG_WRITES
#define IOP_ENABLE_BLE_CONFIG_WRITES 1
#endif
#ifndef IOP_ENABLE_BLE_DIAGNOSTICS
#define IOP_ENABLE_BLE_DIAGNOSTICS 1
#endif
#ifndef IOP_ENABLE_BLE_SECURITY
#define IOP_ENABLE_BLE_SECURITY 0
#endif
#ifndef IOP_ENABLE_BLE_VERBOSE_LOGGING
#define IOP_ENABLE_BLE_VERBOSE_LOGGING 0
#endif

// Security builds must supply a provisioned passkey; no shared default secret.
#if IOP_ENABLE_BLE_SECURITY && !defined(IOP_BLE_PASSKEY)
#error "Security requires IOP_BLE_PASSKEY (0..999999), provisioned outside source control"
#endif
#if IOP_ENABLE_BLE_SECURITY && (IOP_BLE_PASSKEY < 0 || IOP_BLE_PASSKEY > 999999)
#error "Invalid IOP_BLE_PASSKEY"
#endif

namespace iop::config::ble {
constexpr bool kEnabled = IOP_ENABLE_BLE != 0;
constexpr bool kConfigWrites = IOP_ENABLE_BLE_CONFIG_WRITES != 0;
constexpr bool kDiagnostics = IOP_ENABLE_BLE_DIAGNOSTICS != 0;
constexpr bool kSecurity = IOP_ENABLE_BLE_SECURITY != 0;
constexpr bool kVerboseLogging = IOP_ENABLE_BLE_VERBOSE_LOGGING != 0;
constexpr uint8_t kProtocolVersion = 1;
constexpr char kDeviceNamePrefix[] = "IOP-NODE-";
constexpr char kFirmwareVersion[] = "game-nodes-ble-1";
constexpr char kHardwareProfile[] = "ESP32-CP2102/ST7565R/SX1278-433";
constexpr uint16_t kAdvertisingIntervalUnits = 320;  // 200 ms, units of 0.625 ms.
constexpr uint8_t kMaxConnections = 1;
constexpr uint16_t kPreferredMtu = 64;
constexpr uint32_t kNotificationIntervalMs = 250;
constexpr size_t kQueueDepth = 8;
constexpr size_t kNameLength = 16;
constexpr size_t kMaxPacketSize = 96;
constexpr uint8_t kCommandBudgetPerLoop = 2;
constexpr uint32_t kMinTimingMs = 100;
constexpr uint32_t kMaxTimingMs = 3600000;
}  // namespace iop::config::ble
