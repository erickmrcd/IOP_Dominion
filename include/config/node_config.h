#pragma once

#include <stdint.h>

#include "core/constants.h"
#include "config/game_config.h"
#include "config/mission_config.h"
#include "core/types.h"

#ifndef IOP_NODE_ID
#define IOP_NODE_ID 1
#endif

#ifndef IOP_NODE_ROLE
#define IOP_NODE_ROLE 1
#endif

#ifndef IOP_DEFAULT_DATA_DOWNLOAD
#define IOP_DEFAULT_DATA_DOWNLOAD 0
#endif

#ifndef IOP_MISSION_FIXED_ARMY
#define IOP_MISSION_FIXED_ARMY 0
#endif

namespace iop::config::node {

// 0: selector normal; 1: USA/azul; 2: ESP/rojo.
static_assert(IOP_MISSION_FIXED_ARMY >= 0 && IOP_MISSION_FIXED_ARMY <= 2,
              "IOP_MISSION_FIXED_ARMY must be 0, 1 or 2");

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
  uint32_t lora_frequency_hz;
  int8_t lora_tx_power_dbm;
  uint8_t lora_sync_word;
  uint32_t capture_hold_ms;
  uint32_t neutralize_hold_ms;
  uint32_t token_duration_ms;
  uint16_t total_tokens;
  GameModeType default_game_mode;
  const DownloadMissionConfig* download_mission;
  uint8_t fixed_mission_army;
  uint8_t small_map_threshold;
  uint32_t superiority_hold_ms;
  uint32_t disable_warning_ms;
  uint8_t default_active_node_count;
  uint16_t initial_team_tickets;
  uint8_t superiority_drain_step;
  uint32_t superiority_drain_interval_ms;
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
  config.lora_frequency_hz = 433000000UL;
  config.lora_tx_power_dbm = 17;
  config.lora_sync_word = 0x34;
  config.capture_hold_ms = game::kDefaultCaptureHoldMs;
  config.neutralize_hold_ms = game::kDefaultNeutralizeHoldMs;
  config.token_duration_ms = game::kDefaultTokenDurationMs;
  config.total_tokens = game::kDefaultTotalTokens;
  config.default_game_mode = IOP_DEFAULT_DATA_DOWNLOAD ? GameModeType::DATA_DOWNLOAD
                                                      : GameModeType::ESCALATION;
  config.download_mission = &mission::kFieldMission;
  config.fixed_mission_army = IOP_MISSION_FIXED_ARMY;
  config.small_map_threshold = game::kDefaultSmallMapThreshold;
  config.superiority_hold_ms = game::kDefaultEscalationSuperiorityHoldMs;
  config.disable_warning_ms = game::kDefaultEscalationWarningMs;
  config.default_active_node_count = constants::kDefaultActiveMatchNodes;
  config.initial_team_tickets = game::kDefaultTeamTickets;
  config.superiority_drain_step = game::kDefaultSuperiorityDrainStep;
  config.superiority_drain_interval_ms = game::kDefaultSuperiorityDrainIntervalMs;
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
      break;
    case 2:
      config.build_label = "node2";
      config.visible_name = "BRAVO";
      break;
    case 3:
      config.build_label = "node3";
      config.visible_name = "CHARLIE";
      break;
    case 4:
      config.build_label = "organizer";
      config.visible_name = "ORGANIZER";
      config.role = NodeRole::Organizer;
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

}  // namespace iop::config::node
