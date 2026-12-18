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

#ifndef IOP_FIELD_PROFILE
#define IOP_FIELD_PROFILE 0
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
constexpr bool kFieldProfile = IOP_FIELD_PROFILE != 0;
constexpr uint8_t kMaxFieldPoints = constants::kMaxNetworkNodes - 1U;

constexpr uint8_t fieldNodeId(uint8_t point_index) {
  return static_cast<uint8_t>(point_index + 1U +
                              (point_index + 1U >= kOrganizerNodeId ? 1U : 0U));
}

constexpr uint8_t maxActiveNodes() {
  return kFieldProfile ? kMaxFieldPoints : constants::kMaxNetworkNodes;
}

constexpr bool validFieldIdentity(uint8_t node_id, uint8_t point_count) {
  return point_count >= 1U && point_count <= kMaxFieldPoints && node_id >= 1U &&
         node_id <= constants::kMaxNetworkNodes && node_id != kOrganizerNodeId &&
         node_id <= fieldNodeId(point_count - 1U);
}

inline NodeRuntimeConfig makeCurrentNodeConfig(uint8_t node_id = kNodeId) {
  NodeRuntimeConfig config{};
  config.node_id = node_id;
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
  if (kFieldProfile) config.default_game_mode = GameModeType::CONQUEST_SUPERIORITY;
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

  switch (node_id) {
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
    case 5: config.build_label = "node5"; config.visible_name = "ECHO"; break;
    case 6: config.build_label = "node6"; config.visible_name = "FOXTROT"; break;
    case 7: config.build_label = "node7"; config.visible_name = "GOLF"; break;
    case 8: config.build_label = "node8"; config.visible_name = "HOTEL"; break;
    default:
      config.build_label = "node-unknown";
      config.visible_name = "UNKNOWN";
      break;
  }

  return config;
}

inline NodeRuntimeConfig& runtimeConfig() {
  static NodeRuntimeConfig config = makeCurrentNodeConfig();
  return config;
}

inline const NodeRuntimeConfig& current() { return runtimeConfig(); }

// Invocar desde la HAL antes del bring-up. La identidad no cambia en partida.
inline bool configureFieldIdentity(uint8_t node_id, uint8_t point_count) {
  if (!kFieldProfile || !validFieldIdentity(node_id, point_count)) return false;
  auto config = makeCurrentNodeConfig(node_id);
  config.default_active_node_count = point_count;
  // Distintos periodos evitan que arranques simultaneos mantengan TX en fase.
  const uint32_t base = point_count > 2U ? point_count * 500UL : 1000UL;
  config.distributed.heartbeat_interval_ms = base + node_id * 53UL;
  config.distributed.remote_stale_threshold_ms =
      config.distributed.heartbeat_interval_ms * 3UL;
  config.distributed.remote_timeout_ms = config.distributed.heartbeat_interval_ms * 5UL;
  runtimeConfig() = config;
  return true;
}

inline const char* label() {
  return current().build_label;
}

inline const char* visibleName() {
  return current().visible_name;
}

}  // namespace iop::config::node
