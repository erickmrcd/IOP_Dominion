#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

enum class SystemEventType : uint8_t {
  None = 0,
  StateChanged = 1,
  OwnershipEstablished = 2,
  Neutralized = 3,
  TokenChanged = 4,
  RemotePacketAccepted = 5,
};

struct SystemEvent {
  SystemEventType type = SystemEventType::None;
  Team team = Team::None;
  uint8_t source_node_id = 0;
  uint32_t timestamp_ms = 0;
};

}  // namespace iop
