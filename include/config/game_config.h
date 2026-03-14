#pragma once

#include <stdint.h>

namespace iop::config::game {

constexpr uint32_t kInputPollMs = 10;
constexpr uint32_t kLogicTickMs = 20;
constexpr uint32_t kDisplayRefreshMs = 200;
constexpr uint32_t kHeartbeatIntervalMs = 1000;

constexpr uint32_t kButtonDebounceMs = 40;
constexpr uint32_t kCaptureHoldMs = 10000;
constexpr uint32_t kNeutralizeHoldMs = 10000;
constexpr uint32_t kCaptureCompleteSignalMs = 10000;

constexpr uint16_t kDefaultTotalTokens = 100;
constexpr uint32_t kTokenDurationMs = 9000;

constexpr uint32_t kLedBlinkIntervalMs = 350;
constexpr uint32_t kBuzzerPulseIntervalMs = 350;
constexpr uint32_t kRemoteTimeoutMs = 5000;

}  // namespace iop::config::game
