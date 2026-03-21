#pragma once

#include <stdint.h>

namespace iop::config::app {

constexpr uint32_t kSerialBaudRate = 115200;
constexpr uint32_t kBootSplashMs = 1200;
constexpr uint32_t kSelfTestBootHoldMs = 1200;
constexpr uint32_t kSelfTestStepAdvanceMs = 900;
constexpr uint32_t kSelfTestOutputExerciseMs = 1800;
constexpr uint32_t kDisplayBootRefreshMs = 150;

}  // namespace iop::config::app
