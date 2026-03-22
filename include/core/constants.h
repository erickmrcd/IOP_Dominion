#pragma once

#include <stdint.h>

namespace iop::constants {

constexpr uint8_t kInvalidNodeId = 0;
constexpr uint8_t kMaxNetworkNodes = 8;
constexpr uint8_t kMaxVisibleRemoteNodes = 3;
constexpr uint8_t kMaxTopologyLinks = 3;
constexpr uint8_t kDefaultActiveMatchNodes = 3;

constexpr uint8_t kScreenColumns = 16;
constexpr uint8_t kScreenRows = 8;
constexpr uint8_t kProgressBarWidth = 16;

constexpr uint8_t kProtocolVersion = 1;

}  // namespace iop::constants
