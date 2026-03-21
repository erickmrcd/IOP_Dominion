#pragma once

#include <stddef.h>
#include <stdint.h>

#include "core/constants.h"
#include "core/types.h"

namespace iop {

#if defined(_MSC_VER)
#pragma pack(push, 1)
#define IOP_PROTOCOL_PACKED
#else
#define IOP_PROTOCOL_PACKED __attribute__((packed))
#endif

enum class MessageType : uint8_t {
  HELLO = 1,
  HEARTBEAT = 2,
  STATE_SNAPSHOT = 3,
  SELF_TEST_PING = 4,
  ADMIN_COMMAND = 5,
};

enum ProtocolFlags : uint8_t {
  kFlagDegradedMode = 0x01,
  kFlagDisplayReady = 0x02,
  kFlagLoRaReady = 0x04,
  kFlagSelfTestActive = 0x08,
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
} IOP_PROTOCOL_PACKED;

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
  if (status.self_test_active) {
    flags |= kFlagSelfTestActive;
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

inline void finalizePacket(StatePacket& packet) {
  packet.checksum = computeChecksum(packet);
}

inline StatePacket makeStatePacket(const LocalNodeStatus& status, const MessageType message_type,
                                   const uint32_t uptime_ms) {
  StatePacket packet{};
  packet.protocol_version = constants::kProtocolVersion;
  packet.message_type = static_cast<uint8_t>(message_type);
  packet.node_id = status.node_id;
  packet.node_role = static_cast<uint8_t>(status.role);
  packet.owner_state = static_cast<uint8_t>(status.owner);
  packet.control_state = static_cast<uint8_t>(status.state);
  packet.active_team = static_cast<uint8_t>(status.active_team);
  packet.capture_progress = status.capture_progress_percent;
  packet.token_count = status.token_count;
  packet.logical_tick = status.logical_tick;
  packet.uptime_ms = uptime_ms;
  packet.flags = makeProtocolFlags(status);
  finalizePacket(packet);
  return packet;
}

inline bool validatePacket(const StatePacket& packet) {
  return packet.protocol_version == constants::kProtocolVersion &&
         packet.checksum == computeChecksum(packet);
}

}  // namespace iop

#if defined(_MSC_VER)
#pragma pack(pop)
#endif

#undef IOP_PROTOCOL_PACKED

static_assert(sizeof(iop::StatePacket) == 20, "StatePacket size must stay stable");
