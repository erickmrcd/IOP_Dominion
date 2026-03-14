#pragma once

#include <stddef.h>
#include <stdint.h>

#include "core/constants.h"
#include "core/types.h"

namespace iop {

enum class MessageType : uint8_t {
  HELLO = 1,
  HEARTBEAT = 2,
  STATE_SNAPSHOT = 3,
  ACK = 4,
  ADMIN_COMMAND = 5,
};

enum ProtocolFlags : uint8_t {
  kFlagDegradedMode = 0x01,
  kFlagDisplayReady = 0x02,
  kFlagLoRaReady = 0x04,
};

struct StatePacket {
  uint8_t protocol_version;
  uint8_t message_type;
  uint8_t node_id;
  uint8_t node_role;
  uint8_t owner_state;
  uint8_t control_state;
  uint8_t active_team;
  uint8_t capture_progress;
  uint16_t token_count;
  uint32_t logical_tick;
  uint32_t uptime_ms;
  uint8_t flags;
  uint8_t checksum;
} __attribute__((packed));

inline uint8_t makeProtocolFlags(const LocalNodeStatus& status) {
  uint8_t flags = 0;
  if (status.degraded_mode) {
    flags |= kFlagDegradedMode;
  }
  if (status.display_ready) {
    flags |= kFlagDisplayReady;
  }
  if (status.lora_ready) {
    flags |= kFlagLoRaReady;
  }
  return flags;
}

inline bool protocolFlagSet(const uint8_t flags, const uint8_t mask) {
  return (flags & mask) != 0U;
}

inline uint8_t computeChecksum(const StatePacket& packet) {
  const uint8_t* raw = reinterpret_cast<const uint8_t*>(&packet);
  uint8_t checksum = 0;
  for (size_t i = 0; i < sizeof(StatePacket) - 1U; ++i) {
    checksum ^= raw[i];
  }
  return checksum;
}

inline bool validatePacket(const StatePacket& packet) {
  return packet.protocol_version == constants::kProtocolVersion &&
         packet.checksum == computeChecksum(packet);
}

}  // namespace iop

static_assert(sizeof(iop::StatePacket) == 20, "StatePacket size must stay stable");
