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
  MATCH_CONFIG_REQUEST = 15,
  SUPERIORITY_STARTED = 16,
  SUPERIORITY_LOST = 17,
  OBJECTIVE_WARNING = 18,
  OBJECTIVE_DISABLED = 19,
  MATCH_WON = 20,
  MODE_PROGRESS = 21,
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

inline bool isKnownGameModeValue(const uint8_t raw_game_mode) {
  switch (static_cast<GameModeType>(raw_game_mode)) {
    case GameModeType::Unknown:
    case GameModeType::ESCALATION:
    case GameModeType::CONQUEST_SUPERIORITY:
    case GameModeType::KING_OF_THE_HILL:
    case GameModeType::RUSH_OR_SECTOR:
    case GameModeType::DATA_DOWNLOAD:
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
    case MessageType::SUPERIORITY_STARTED:
    case MessageType::SUPERIORITY_LOST:
    case MessageType::OBJECTIVE_WARNING:
    case MessageType::OBJECTIVE_DISABLED:
    case MessageType::MATCH_WON:
    case MessageType::MODE_PROGRESS:
      return true;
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
      return true;
    case MessageType::PING:
    case MessageType::PONG:
    case MessageType::ADMIN_COMMAND:
    case MessageType::MATCH_CONFIG_REQUEST:
    case MessageType::SUPERIORITY_STARTED:
    case MessageType::SUPERIORITY_LOST:
    case MessageType::OBJECTIVE_WARNING:
    case MessageType::OBJECTIVE_DISABLED:
    case MessageType::MATCH_WON:
    case MessageType::MODE_PROGRESS:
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
    case MessageType::SUPERIORITY_STARTED:
      return "SUP+";
    case MessageType::SUPERIORITY_LOST:
      return "SUP-";
    case MessageType::OBJECTIVE_WARNING:
      return "WARN";
    case MessageType::OBJECTIVE_DISABLED:
      return "DIS";
    case MessageType::MATCH_WON:
      return "WIN";
    case MessageType::MODE_PROGRESS:
      return "MODE";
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
    if (local_enabled && match_config->game_mode != GameModeType::DATA_DOWNLOAD) {
      flags |= kMatchFlagLocalNodeEnabled;
    }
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

inline void finalizePacket(StatePacket& packet) {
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

inline bool validatePacket(const StatePacket& packet) {
  return packet.protocol_version == constants::kProtocolVersion &&
         isKnownMessageType(packet.message_type) && isKnownGameModeValue(packet.match_game_mode) &&
         packet.checksum == computeChecksum(packet);
}

// MODE_PROGRESS uses the state slots for two counters. Header, sequence, uptime,
// mode, revision and checksum keep their normal layout.
inline void writeModeProgress(StatePacket& packet, const MatchProgress& progress) {
  const bool hill = packet.match_game_mode == static_cast<uint8_t>(GameModeType::KING_OF_THE_HILL);
  const uint32_t second = hill ? progress.red_hold_ms : progress.rush_sectors_taken;
  packet.owner_state = static_cast<uint8_t>(progress.winner);
  packet.control_state = progress.running ? 1U : 0U;
  packet.logical_tick = hill ? progress.blue_hold_ms : progress.rush_remaining_ms;
  packet.token_count = static_cast<uint16_t>(second);
  packet.capture_progress = static_cast<uint8_t>(second >> 16U);
  packet.active_team = static_cast<uint8_t>(second >> 24U);
  finalizePacket(packet);
}

inline bool readModeProgress(const StatePacket& packet, const MatchConfig& config,
                             MatchProgress& progress) {
  if (packet.message_type != static_cast<uint8_t>(MessageType::MODE_PROGRESS) ||
      packet.node_role != static_cast<uint8_t>(NodeRole::Point) ||
      !gameModeUsesMatchProgress(config.game_mode) || config.active_node_count == 0U ||
      packet.node_id != config.active_node_ids[0] ||
      packet.match_game_mode != static_cast<uint8_t>(config.game_mode) ||
      packet.match_active_node_count != config.active_node_count ||
      packet.match_config_revision != config.config_revision ||
      packet.owner_state > static_cast<uint8_t>(Team::Red) || packet.control_state > 1U ||
      !validatePacket(packet)) return false;

  const uint32_t second = packet.token_count |
      (static_cast<uint32_t>(packet.capture_progress) << 16U) |
      (static_cast<uint32_t>(packet.active_team) << 24U);
  MatchProgress decoded{};
  decoded.winner = static_cast<Team>(packet.owner_state);
  decoded.running = packet.control_state == 1U;
  if (decoded.running && decoded.winner != Team::None) return false;
  if (config.game_mode == GameModeType::KING_OF_THE_HILL) {
    if (packet.logical_tick > config.hill_hold_ms || second > config.hill_hold_ms) return false;
    decoded.blue_hold_ms = packet.logical_tick;
    decoded.red_hold_ms = second;
    if ((decoded.blue_hold_ms == config.hill_hold_ms) != (decoded.winner == Team::Blue) ||
        (decoded.red_hold_ms == config.hill_hold_ms) != (decoded.winner == Team::Red)) return false;
  } else {
    if (packet.logical_tick > config.rush_duration_ms || second > config.active_node_count) return false;
    decoded.rush_remaining_ms = packet.logical_tick;
    decoded.rush_sectors_taken = static_cast<uint8_t>(second);
    if ((decoded.rush_remaining_ms == 0U) != (decoded.winner == Team::Red) ||
        (decoded.rush_sectors_taken == config.active_node_count) != (decoded.winner == Team::Blue)) return false;
  }
  progress = decoded;
  return true;
}

}  // namespace iop

#if defined(_MSC_VER)
#pragma pack(pop)
#endif

#undef IOP_PROTOCOL_PACKED

static_assert(sizeof(iop::StatePacket) == 27, "StatePacket size must stay stable");
