#pragma once

#include <stdint.h>

namespace iop::config::app {

constexpr uint32_t kSerialBaudRate = 115200;
constexpr uint32_t kBootSplashMs = 1200;
constexpr uint32_t kSelfTestBootHoldMs = 1200;
constexpr uint32_t kSelfTestStepAdvanceMs = 900;
constexpr uint32_t kSelfTestOutputExerciseMs = 1800;
constexpr uint32_t kDisplayBootRefreshMs = 150;
constexpr uint32_t kUiRenderMinIntervalMs = 100;
constexpr uint32_t kLoRaPollMs = 20;
constexpr uint32_t kRemoteStateReviewMs = 250;
constexpr uint32_t kGlobalMatchUpdateMs = 200;
constexpr uint32_t kModeSelectorPollMs = 80;
constexpr uint32_t kModeSelectorHoldOpenMs = 1500;
constexpr uint32_t kTouchPollMs = 33;
constexpr uint32_t kOrganizerStatusIntervalMs = 1000;
constexpr uint32_t kControlMessageRetryMs = 1500;

}  // namespace iop::config::app
