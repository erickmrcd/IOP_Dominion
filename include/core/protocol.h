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
  STATE_CHANGED = 4,
  CAPTURE_STARTED = 5,
  CAPTURE_PROGRESS = 6,
  CAPTURE_COMPLETED = 7,
  NEUTRALIZED = 8,
  ERROR_STATUS = 9,
  PING = 10,
  PONG = 11,
  SELF_TEST_PING = 12,
  ADMIN_COMMAND = 13,
  MATCH_CONFIG_ANNOUNCE = 14,
  CONFIG_ANNOUNCE = MATCH_CONFIG_ANNOUNCE,
  MATCH_CONFIG_REQUEST = 15,
  CONFIG_PUSH = 16,
  CONFIG_ACK = 17,
  ORGANIZER_HEARTBEAT = 18,
  MATCH_START = 19,
  MATCH_STOP = 20,
  MATCH_RESET = 21,
  ORGANIZER_PING = 22,
  ORGANIZER_STATUS = 23,
};

enum ProtocolFlags : uint8_t {
  kFlagDegradedMode = 0x01,
  kFlagDisplayReady = 0x02,
  kFlagLoRaReady = 0x04,
  kFlagSelfTestActive = 0x08,
};

enum MatchPacketFlags : uint8_t {
  kMatchFlagLocalSelectionEnabled = 0x01,
  kMatchFlagConfigLocked = 0x02,
  kMatchFlagOrganizerPresent = 0x04,
  kMatchFlagLocalNodeActive = 0x08,
  kMatchFlagLocalNodeEnabled = 0x10,
  kMatchFlagObserverOnly = 0x20,
  kMatchFlagOrganizerControlEnabled = 0x40,
  kMatchFlagConfigPushEnabled = 0x80,
};

enum OrganizerControlFlags : uint8_t {
  kOrganizerControlFlagObserverOnly = 0x01,
  kOrganizerControlFlagApplyLocal = 0x02,
  kOrganizerControlFlagConfigPushEnabled = 0x04,
  kOrganizerControlFlagAllowMatchControl = 0x08,
};

struct StatePacket {
  uint8_t protocol_version;
  uint8_t message_type;
  uint8_t node_id;
  uint8_t node_role;
  uint16_t sequence;
  uint8_t owner_state;
  uint8_t control_state;
  uint8_t active_team;
  uint8_t capture_progress;
  uint16_t token_count;
  uint32_t logical_tick;
  uint32_t uptime_ms;
  uint8_t flags;
  uint8_t match_game_mode;
  uint8_t match_active_node_count;
  uint16_t match_config_revision;
  uint8_t match_flags;
  uint8_t checksum;
} IOP_PROTOCOL_PACKED;

struct OrganizerControlPacket {
  uint8_t protocol_version;
  uint8_t message_type;
  uint8_t source_node_id;
  uint8_t source_role;
  uint16_t sequence;
  uint16_t config_revision;
  uint8_t game_mode;
  uint8_t lifecycle_state;
  uint8_t topology_preset;
  uint8_t active_node_count;
  uint16_t active_node_mask;
  uint16_t initial_team_tickets;
  uint16_t round_time_limit_seconds;
  uint8_t superiority_drain_step;
  uint16_t superiority_drain_interval_seconds;
  uint8_t control_flags;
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

inline bool matchFlagSet(const uint8_t flags, const uint8_t mask) {
  return (flags & mask) != 0U;
}

inline bool organizerControlFlagSet(const uint8_t flags, const uint8_t mask) {
  return (flags & mask) != 0U;
}

inline bool isKnownGameModeValue(const uint8_t raw_game_mode) {
  switch (static_cast<GameModeType>(raw_game_mode)) {
    case GameModeType::Unknown:
    case GameModeType::DOMINATION_SIMPLE:
    case GameModeType::CONQUEST_SUPERIORITY:
    case GameModeType::KING_OF_THE_HILL:
    case GameModeType::RUSH_OR_SECTOR:
      return true;
  }

  return false;
}

inline bool isKnownTopologyPresetValue(const uint8_t raw_topology_preset) {
  switch (static_cast<TopologyPreset>(raw_topology_preset)) {
    case TopologyPreset::Unknown:
    case TopologyPreset::Linear:
    case TopologyPreset::HubAndSpoke:
    case TopologyPreset::Triangle:
    case TopologyPreset::Custom:
      return true;
  }

  return false;
}

inline bool isKnownLifecycleStateValue(const uint8_t raw_lifecycle_state) {
  switch (static_cast<MatchLifecycleState>(raw_lifecycle_state)) {
    case MatchLifecycleState::Idle:
    case MatchLifecycleState::Configuring:
    case MatchLifecycleState::Ready:
    case MatchLifecycleState::Running:
    case MatchLifecycleState::Stopped:
    case MatchLifecycleState::ResetPending:
      return true;
  }

  return false;
}

inline bool isKnownMessageType(const uint8_t raw_message_type) {
  switch (static_cast<MessageType>(raw_message_type)) {
    case MessageType::HELLO:
    case MessageType::HEARTBEAT:
    case MessageType::STATE_SNAPSHOT:
    case MessageType::STATE_CHANGED:
    case MessageType::CAPTURE_STARTED:
    case MessageType::CAPTURE_PROGRESS:
    case MessageType::CAPTURE_COMPLETED:
    case MessageType::NEUTRALIZED:
    case MessageType::ERROR_STATUS:
    case MessageType::PING:
    case MessageType::PONG:
    case MessageType::SELF_TEST_PING:
    case MessageType::ADMIN_COMMAND:
    case MessageType::MATCH_CONFIG_ANNOUNCE:
    case MessageType::MATCH_CONFIG_REQUEST:
    case MessageType::CONFIG_PUSH:
    case MessageType::CONFIG_ACK:
    case MessageType::ORGANIZER_HEARTBEAT:
    case MessageType::MATCH_START:
    case MessageType::MATCH_STOP:
    case MessageType::MATCH_RESET:
    case MessageType::ORGANIZER_PING:
    case MessageType::ORGANIZER_STATUS:
      return true;
  }

  return false;
}

inline bool isOrganizerControlMessage(const MessageType message_type) {
  switch (message_type) {
    case MessageType::CONFIG_PUSH:
    case MessageType::CONFIG_ACK:
    case MessageType::MATCH_START:
    case MessageType::MATCH_STOP:
    case MessageType::MATCH_RESET:
    case MessageType::ORGANIZER_PING:
      return true;
    case MessageType::HELLO:
    case MessageType::HEARTBEAT:
    case MessageType::STATE_SNAPSHOT:
    case MessageType::STATE_CHANGED:
    case MessageType::CAPTURE_STARTED:
    case MessageType::CAPTURE_PROGRESS:
    case MessageType::CAPTURE_COMPLETED:
    case MessageType::NEUTRALIZED:
    case MessageType::ERROR_STATUS:
    case MessageType::PING:
    case MessageType::PONG:
    case MessageType::SELF_TEST_PING:
    case MessageType::ADMIN_COMMAND:
    case MessageType::MATCH_CONFIG_ANNOUNCE:
    case MessageType::MATCH_CONFIG_REQUEST:
    case MessageType::ORGANIZER_HEARTBEAT:
    case MessageType::ORGANIZER_STATUS:
      return false;
  }

  return false;
}

inline bool isStateBearingMessage(const MessageType message_type) {
  switch (message_type) {
    case MessageType::HEARTBEAT:
    case MessageType::STATE_SNAPSHOT:
    case MessageType::STATE_CHANGED:
    case MessageType::CAPTURE_STARTED:
    case MessageType::CAPTURE_PROGRESS:
    case MessageType::CAPTURE_COMPLETED:
    case MessageType::NEUTRALIZED:
    case MessageType::ERROR_STATUS:
    case MessageType::SELF_TEST_PING:
    case MessageType::HELLO:
    case MessageType::MATCH_CONFIG_ANNOUNCE:
    case MessageType::ORGANIZER_HEARTBEAT:
    case MessageType::ORGANIZER_STATUS:
      return true;
    case MessageType::PING:
    case MessageType::PONG:
    case MessageType::ADMIN_COMMAND:
    case MessageType::MATCH_CONFIG_REQUEST:
    case MessageType::CONFIG_PUSH:
    case MessageType::CONFIG_ACK:
    case MessageType::MATCH_START:
    case MessageType::MATCH_STOP:
    case MessageType::MATCH_RESET:
    case MessageType::ORGANIZER_PING:
      return false;
  }

  return false;
}

inline const char* messageTypeShortName(const MessageType message_type) {
  switch (message_type) {
    case MessageType::HELLO:
      return "HELLO";
    case MessageType::HEARTBEAT:
      return "HB";
    case MessageType::STATE_SNAPSHOT:
      return "SNAP";
    case MessageType::STATE_CHANGED:
      return "CHG";
    case MessageType::CAPTURE_STARTED:
      return "CAPS";
    case MessageType::CAPTURE_PROGRESS:
      return "PROG";
    case MessageType::CAPTURE_COMPLETED:
      return "DONE";
    case MessageType::NEUTRALIZED:
      return "NEUT";
    case MessageType::ERROR_STATUS:
      return "ERR";
    case MessageType::PING:
      return "PING";
    case MessageType::PONG:
      return "PONG";
    case MessageType::SELF_TEST_PING:
      return "TEST";
    case MessageType::ADMIN_COMMAND:
      return "ADM";
    case MessageType::MATCH_CONFIG_ANNOUNCE:
      return "CFG";
    case MessageType::MATCH_CONFIG_REQUEST:
      return "REQ";
    case MessageType::CONFIG_PUSH:
      return "PUSH";
    case MessageType::CONFIG_ACK:
      return "ACK";
    case MessageType::ORGANIZER_HEARTBEAT:
      return "ORGHB";
    case MessageType::MATCH_START:
      return "START";
    case MessageType::MATCH_STOP:
      return "STOP";
    case MessageType::MATCH_RESET:
      return "RESET";
    case MessageType::ORGANIZER_PING:
      return "OPING";
    case MessageType::ORGANIZER_STATUS:
      return "OSTAT";
    default:
      return "UNK";
  }
}

inline uint8_t makeMatchPacketFlags(const MatchConfig* match_config) {
  if (match_config == nullptr) {
    return 0U;
  }

  uint8_t flags = 0U;
  if (match_config->local_selection_enabled) {
    flags |= kMatchFlagLocalSelectionEnabled;
  }
  if (match_config->config_locked) {
    flags |= kMatchFlagConfigLocked;
  }
  if (match_config->organizer_present) {
    flags |= kMatchFlagOrganizerPresent;
  }
  if (match_config->observer_only_mode) {
    flags |= kMatchFlagObserverOnly;
  }
  if (match_config->organizer_control_enabled) {
    flags |= kMatchFlagOrganizerControlEnabled;
  }
  if (match_config->config_push_enabled) {
    flags |= kMatchFlagConfigPushEnabled;
  }
  if (match_config->local_node_id != constants::kInvalidNodeId) {
    bool local_active = false;
    bool local_enabled = false;
    for (uint8_t i = 0; i < match_config->active_node_count; ++i) {
      if (match_config->active_node_ids[i] == match_config->local_node_id) {
        local_active = true;
        break;
      }
    }
    for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
      if (match_config->topology.nodes[i].node_id == match_config->local_node_id) {
        local_enabled = match_config->topology.nodes[i].enabled_for_mode;
        break;
      }
    }
    if (local_active) {
      flags |= kMatchFlagLocalNodeActive;
    }
    if (local_enabled) {
      flags |= kMatchFlagLocalNodeEnabled;
    }
  }
  return flags;
}

inline uint16_t makeActiveNodeMask(const MatchConfig& match_config) {
  uint16_t mask = 0U;
  for (uint8_t i = 0; i < match_config.active_node_count; ++i) {
    const uint8_t node_id = match_config.active_node_ids[i];
    if (node_id == constants::kInvalidNodeId || node_id > constants::kMaxNetworkNodes) {
      continue;
    }
    mask |= static_cast<uint16_t>(1U << remoteIndexFromNodeId(node_id));
  }
  return mask;
}

inline uint8_t makeOrganizerControlFlags(const MatchConfig& match_config, const bool apply_local) {
  uint8_t flags = 0U;
  if (match_config.observer_only_mode) {
    flags |= kOrganizerControlFlagObserverOnly;
  }
  if (apply_local) {
    flags |= kOrganizerControlFlagApplyLocal;
  }
  if (match_config.config_push_enabled) {
    flags |= kOrganizerControlFlagConfigPushEnabled;
  }
  if (match_config.allow_match_control) {
    flags |= kOrganizerControlFlagAllowMatchControl;
  }
  return flags;
}

inline uint8_t computeChecksum(const StatePacket& packet) {
  const uint8_t* raw = reinterpret_cast<const uint8_t*>(&packet);
  uint8_t checksum = 0;
  for (size_t i = 0; i < sizeof(StatePacket) - 1U; ++i) {
    checksum ^= raw[i];
  }
  return checksum;
}

inline uint8_t computeChecksum(const OrganizerControlPacket& packet) {
  const uint8_t* raw = reinterpret_cast<const uint8_t*>(&packet);
  uint8_t checksum = 0;
  for (size_t i = 0; i < sizeof(OrganizerControlPacket) - 1U; ++i) {
    checksum ^= raw[i];
  }
  return checksum;
}

inline void finalizePacket(StatePacket& packet) {
  packet.checksum = computeChecksum(packet);
}

inline void finalizePacket(OrganizerControlPacket& packet) {
  packet.checksum = computeChecksum(packet);
}

inline StatePacket makeStatePacket(const LocalNodeStatus& status, const MessageType message_type,
                                   const uint16_t sequence, const uint32_t uptime_ms,
                                   const MatchConfig* match_config = nullptr) {
  StatePacket packet{};
  packet.protocol_version = constants::kProtocolVersion;
  packet.message_type = static_cast<uint8_t>(message_type);
  packet.node_id = status.node_id;
  packet.node_role = static_cast<uint8_t>(status.role);
  packet.sequence = sequence;
  packet.owner_state = static_cast<uint8_t>(status.owner);
  packet.control_state = static_cast<uint8_t>(status.state);
  packet.active_team = static_cast<uint8_t>(status.active_team);
  packet.capture_progress = status.capture_progress_percent;
  packet.token_count = status.token_count;
  packet.logical_tick = status.logical_tick;
  packet.uptime_ms = uptime_ms;
  packet.flags = makeProtocolFlags(status);
  packet.match_game_mode =
      (match_config != nullptr) ? static_cast<uint8_t>(match_config->game_mode)
                                : static_cast<uint8_t>(GameModeType::Unknown);
  packet.match_active_node_count = (match_config != nullptr) ? match_config->active_node_count : 0U;
  packet.match_config_revision = (match_config != nullptr) ? match_config->config_revision : 0U;
  packet.match_flags = makeMatchPacketFlags(match_config);
  finalizePacket(packet);
  return packet;
}

inline OrganizerControlPacket makeOrganizerControlPacket(const MatchConfig& match_config,
                                                         const MessageType message_type,
                                                         const uint8_t source_node_id,
                                                         const NodeRole source_role,
                                                         const uint16_t sequence,
                                                         const bool apply_local) {
  OrganizerControlPacket packet{};
  packet.protocol_version = constants::kProtocolVersion;
  packet.message_type = static_cast<uint8_t>(message_type);
  packet.source_node_id = source_node_id;
  packet.source_role = static_cast<uint8_t>(source_role);
  packet.sequence = sequence;
  packet.config_revision = match_config.config_revision;
  packet.game_mode = static_cast<uint8_t>(match_config.game_mode);
  packet.lifecycle_state = static_cast<uint8_t>(match_config.lifecycle_state);
  packet.topology_preset = static_cast<uint8_t>(match_config.topology_preset);
  packet.active_node_count = match_config.active_node_count;
  packet.active_node_mask = makeActiveNodeMask(match_config);
  packet.initial_team_tickets = match_config.initial_team_tickets;
  packet.round_time_limit_seconds = match_config.round_time_limit_seconds;
  packet.superiority_drain_step = match_config.superiority_drain_step;
  packet.superiority_drain_interval_seconds =
      static_cast<uint16_t>(match_config.superiority_drain_interval_ms / 1000U);
  packet.control_flags = makeOrganizerControlFlags(match_config, apply_local);
  finalizePacket(packet);
  return packet;
}

inline bool validatePacket(const StatePacket& packet) {
  return packet.protocol_version == constants::kProtocolVersion &&
         isKnownMessageType(packet.message_type) && isKnownGameModeValue(packet.match_game_mode) &&
         packet.checksum == computeChecksum(packet);
}

inline bool validatePacket(const OrganizerControlPacket& packet) {
  return packet.protocol_version == constants::kProtocolVersion &&
         isKnownMessageType(packet.message_type) &&
         isOrganizerControlMessage(static_cast<MessageType>(packet.message_type)) &&
         isKnownGameModeValue(packet.game_mode) &&
         isKnownTopologyPresetValue(packet.topology_preset) &&
         isKnownLifecycleStateValue(packet.lifecycle_state) &&
         packet.checksum == computeChecksum(packet);
}

}  // namespace iop

#if defined(_MSC_VER)
#pragma pack(pop)
#endif

#undef IOP_PROTOCOL_PACKED

static_assert(sizeof(iop::StatePacket) == 26, "StatePacket size must stay stable");
static_assert(sizeof(iop::OrganizerControlPacket) == 23,
              "OrganizerControlPacket size must stay stable");
