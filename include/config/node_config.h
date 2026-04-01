#pragma once

#include <stdint.h>

#include "core/constants.h"
#include "config/game_config.h"
#include "core/types.h"

#ifndef IOP_NODE_ID
#define IOP_NODE_ID 1
#endif

#ifndef IOP_NODE_ROLE
#define IOP_NODE_ROLE 1
#endif

namespace iop::config::node {

struct DistributedRuntimeConfig {
  uint8_t protocol_version;
  uint8_t max_known_nodes;
  uint32_t heartbeat_interval_ms;
  uint32_t remote_stale_threshold_ms;
  uint32_t remote_timeout_ms;
  bool organizer_listener_reserved;
};

struct NodeRuntimeConfig {
  uint8_t node_id;
  NodeRole role;
  const char* build_label;
  const char* visible_name;
  const char* board_label;
  uint32_t lora_frequency_hz;
  int8_t lora_tx_power_dbm;
  uint8_t lora_sync_word;
  uint32_t capture_hold_ms;
  uint32_t neutralize_hold_ms;
  uint32_t token_duration_ms;
  uint16_t total_tokens;
  GameModeType default_game_mode;
  uint8_t default_active_node_count;
  uint16_t initial_team_tickets;
  uint8_t superiority_drain_step;
  uint32_t superiority_drain_interval_ms;
  uint16_t default_round_time_limit_seconds;
  uint16_t default_preparation_seconds;
  bool observer_only_default;
  bool control_messages_default_enabled;
  bool config_push_placeholder_default;
  DistributedRuntimeConfig distributed;
};

constexpr uint8_t kNodeId = IOP_NODE_ID;
constexpr NodeRole kNodeRole = static_cast<NodeRole>(IOP_NODE_ROLE);
constexpr uint8_t kPrimaryPointCount = 3;
constexpr uint8_t kOrganizerNodeId = 4;

inline NodeRuntimeConfig makeCurrentNodeConfig() {
  NodeRuntimeConfig config{};
  config.node_id = kNodeId;
  config.role = kNodeRole;
  config.board_label = "ESP32-S3 organizer (provisional)";
  config.lora_frequency_hz = 433000000UL;
  config.lora_tx_power_dbm = 17;
  config.lora_sync_word = 0x34;
  config.capture_hold_ms = game::kDefaultCaptureHoldMs;
  config.neutralize_hold_ms = game::kDefaultNeutralizeHoldMs;
  config.token_duration_ms = game::kDefaultTokenDurationMs;
  config.total_tokens = game::kDefaultTotalTokens;
  config.default_game_mode = GameModeType::DOMINATION_SIMPLE;
  config.default_active_node_count = constants::kDefaultActiveMatchNodes;
  config.initial_team_tickets = game::kDefaultTeamTickets;
  config.superiority_drain_step = game::kDefaultSuperiorityDrainStep;
  config.superiority_drain_interval_ms = game::kDefaultSuperiorityDrainIntervalMs;
  config.default_round_time_limit_seconds = 900;
  config.default_preparation_seconds = 30;
  config.observer_only_default = false;
  config.control_messages_default_enabled = true;
  config.config_push_placeholder_default = true;
  config.distributed.protocol_version = constants::kProtocolVersion;
  config.distributed.max_known_nodes = constants::kMaxNetworkNodes;
  config.distributed.heartbeat_interval_ms = game::kHeartbeatIntervalMs;
  config.distributed.remote_stale_threshold_ms = 2500;
  config.distributed.remote_timeout_ms = game::kRemoteTimeoutMs;
  config.distributed.organizer_listener_reserved = true;

  switch (kNodeId) {
    case 1:
      config.build_label = "node1";
      config.visible_name = "ALFA";
      config.board_label = "ESP32 DevKit field node";
      break;
    case 2:
      config.build_label = "node2";
      config.visible_name = "BRAVO";
      config.board_label = "ESP32 DevKit field node";
      break;
    case 3:
      config.build_label = "node3";
      config.visible_name = "CHARLIE";
      config.board_label = "ESP32 DevKit field node";
      break;
    case 4:
      config.build_label = "organizer_hmi";
      config.visible_name = "ORGANIZER";
      config.role = NodeRole::Organizer;
      config.board_label = "ESP32-S3 organizer HMI";
      break;
    default:
      config.build_label = "node-unknown";
      config.visible_name = "UNKNOWN";
      break;
  }

  return config;
}

inline const NodeRuntimeConfig& current() {
  static const NodeRuntimeConfig kCurrent = makeCurrentNodeConfig();
  return kCurrent;
}

inline const char* label() {
  return current().build_label;
}

inline const char* visibleName() {
  return current().visible_name;
}

inline const char* boardLabel() {
  return current().board_label;
}

}  // namespace iop::config::node
