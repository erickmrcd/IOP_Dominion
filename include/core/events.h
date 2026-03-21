#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

enum class SystemEventType : uint8_t {
  None = 0,
  ButtonPressed = 1,
  ButtonReleased = 2,
  HoldThresholdReached = 3,
  CaptureCompleted = 4,
  NeutralizationCompleted = 5,
  RemoteStateReceived = 6,
  CommTimeout = 7,
  SelfTestModeRequested = 8,
};

struct SystemEvent {
  SystemEventType type = SystemEventType::None;
  Team team = Team::None;
  uint8_t source_node_id = 0;
  uint32_t timestamp_ms = 0;
  uint32_t value = 0;
};

}  // namespace iop
