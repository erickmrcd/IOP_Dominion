#pragma once

#include <stdint.h>

namespace iop::config::game {

constexpr uint32_t kInputPollMs = 10;
constexpr uint32_t kLogicTickMs = 20;
constexpr uint32_t kDisplayRefreshMs = 200;
constexpr uint32_t kHeartbeatIntervalMs = 1000;

constexpr uint32_t kButtonDebounceMs = 35;
constexpr uint32_t kCaptureCompleteSignalMs = 1800;
constexpr uint32_t kRemoteTimeoutMs = 5000;

constexpr uint32_t kStatusLedBlinkIntervalMs = 300;
constexpr uint32_t kAuxOutputBlinkIntervalMs = 350;
constexpr uint32_t kBuzzerPulseIntervalMs = 250;

constexpr uint32_t kDefaultCaptureHoldMs = 8000;
constexpr uint32_t kDefaultNeutralizeHoldMs = 8000;
constexpr uint32_t kDefaultTokenDurationMs = 9000;
constexpr uint16_t kDefaultTotalTokens = 100;
constexpr uint8_t kDefaultSmallMapThreshold = 3;
constexpr uint32_t kDefaultEscalationSuperiorityHoldMs = 30000;
constexpr uint32_t kDefaultEscalationWarningMs = 5000;
constexpr uint16_t kDefaultTeamTickets = 100;
constexpr uint8_t kDefaultSuperiorityDrainStep = 1;
constexpr uint32_t kDefaultSuperiorityDrainIntervalMs = 5000;
constexpr uint32_t kDefaultHillHoldMs = 60000;
constexpr uint32_t kDefaultRushDurationMs = 300000;
constexpr uint16_t kRelayTokens = 100;
constexpr uint32_t kRelayTokenMs = 18000;

}  // namespace iop::config::game
