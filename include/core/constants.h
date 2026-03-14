#pragma once

#include <stdint.h>

namespace iop::constants {

constexpr uint8_t kProtocolVersion = 1;
constexpr uint8_t kDisplayCols = 16;
constexpr uint8_t kDisplayRows = 2;
constexpr uint8_t kRemoteLinesPerScreen = 2;
constexpr uint32_t kDisplayRefreshMs = 200;

}  // namespace iop::constants

