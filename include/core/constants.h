#pragma once

#include <stdint.h>

namespace iop::constants {

constexpr uint8_t kInvalidNodeId = 0;
constexpr uint8_t kMaxNetworkNodes = 8;
constexpr uint8_t kMaxVisibleRemoteNodes = 3;
constexpr uint8_t kMaxTopologyLinks = 3;
constexpr uint8_t kDefaultActiveMatchNodes = 3;
constexpr uint8_t kMaxUiMetrics = 6;
constexpr uint8_t kMaxUiRows = 8;
constexpr uint8_t kMaxUiActions = 6;

constexpr uint8_t kScreenColumns = 16;
constexpr uint8_t kScreenRows = 8;
constexpr uint8_t kProgressBarWidth = 16;

constexpr uint8_t kProtocolVersion = 1;
constexpr uint8_t kInvalidSelectionIndex = 0xFF;

}  // namespace iop::constants
