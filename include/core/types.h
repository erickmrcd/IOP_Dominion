#pragma once

#include <stdint.h>

#include "config/game_config.h"
#include "core/constants.h"

namespace iop {

enum class Team : uint8_t {
  None = 0,
  Blue = 1,
  Red = 2,
};

enum class NodeRole : uint8_t {
  Point = 1,
  Organizer = 2,
  Admin = Organizer,
  Observer = 3,
};

enum class ControlState : uint8_t {
  NEUTRAL_IDLE = 0,
  BLUE_CAPTURING = 1,
  RED_CAPTURING = 2,
  BLUE_OWNED = 3,
  RED_OWNED = 4,
  BLUE_NEUTRALIZING = 5,
  RED_NEUTRALIZING = 6,
  SIGNALING_CAPTURE_COMPLETE = 7,
  ERROR_OR_DEGRADED_MODE = 8,
};

enum class BuzzerMode : uint8_t {
  Off = 0,
  Pulse = 1,
  Constant = 2,
};

enum class NodeConnectivityState : uint8_t {
  Unknown = 0,
  Fresh = 1,
  Stale = 2,
  Offline = 3,
};

using RemoteNodeHealth = NodeConnectivityState;

enum class GameModeType : uint8_t {
  Unknown = 0,
  ESCALATION = 1,
  CONQUEST_SUPERIORITY = 2,
  KING_OF_THE_HILL = 3,
  RUSH_OR_SECTOR = 4,
  DATA_DOWNLOAD = 5,
  LOCAL_RELAY = 6,
};

enum class MatchStateQuality : uint8_t {
  Unknown = 0,
  Complete = 1,
  Partial = 2,
  Degraded = 3,
};

enum class GlobalSuperiorityState : uint8_t {
  None = 0,
  Blue = 1,
  Red = 2,
  Contested = 3,
  Degraded = 4,
};

enum class ObjectiveAvailability : uint8_t {
  Active = 0,
  WarningDisable = 1,
  Disabled = 2,
};

enum class ModeSelectionField : uint8_t {
  GameMode = 0,
  ActiveNodeCount = 1,
  LocalNodeId = 2,
  Confirm = 3,
};

struct ButtonSnapshot {
  bool blue_pressed = false;
  bool red_pressed = false;
  bool blue_edge_pressed = false;
  bool red_edge_pressed = false;
  bool blue_edge_released = false;
  bool red_edge_released = false;
  uint32_t blue_held_ms = 0;
  uint32_t red_held_ms = 0;
};

struct OutputFrame {
  bool blue_area_light_on = false;
  bool red_area_light_on = false;
  bool blue_area_light_blink = false;
  bool red_area_light_blink = false;
};

struct NodeDescriptor {
  uint8_t node_id = 0;
  NodeRole role = NodeRole::Point;
  bool active = false;
  bool capturable = false;
  bool enabled_for_mode = false;
  bool contributes_to_superiority = false;
  bool is_hill = false;
  bool is_base = false;
  uint8_t sector_id = 0;
  uint8_t depends_on_node_id = 0;
  uint8_t linked_node_count = 0;
  uint8_t linked_node_ids[constants::kMaxTopologyLinks]{};
};

struct MatchTopology {
  uint8_t node_count = 0;
  NodeDescriptor nodes[constants::kMaxNetworkNodes]{};
};

struct MatchConfig {
  GameModeType game_mode = GameModeType::ESCALATION;
  uint8_t local_node_id = 0;
  NodeRole local_node_role = NodeRole::Point;
  uint8_t active_node_count = 0;
  uint8_t active_node_ids[constants::kMaxNetworkNodes]{};
  MatchTopology topology{};
  uint8_t small_map_threshold = 3;
  uint32_t superiority_hold_ms = 0;
  uint32_t disable_warning_ms = 0;
  uint16_t initial_team_tickets = 0;
  uint16_t current_blue_tickets = 0;
  uint16_t current_red_tickets = 0;
  uint8_t superiority_drain_step = 0;
  uint32_t superiority_drain_interval_ms = 0;
  uint32_t hill_hold_ms = config::game::kDefaultHillHoldMs;
  uint32_t rush_duration_ms = config::game::kDefaultRushDurationMs;
  uint16_t local_token_count = 0;
  uint32_t local_token_duration_ms = 0;
  uint8_t majority_threshold = 0;
  bool local_selection_enabled = false;
  bool organizer_present = false;
  bool config_locked = false;
  uint16_t config_revision = 1;
};

struct LocalNodeStatus {
  uint8_t node_id = 0;
  NodeRole role = NodeRole::Point;
  ControlState state = ControlState::NEUTRAL_IDLE;
  Team owner = Team::None;
  Team active_team = Team::None;
  uint8_t capture_progress_percent = 0;
  uint16_t token_count = 0;
  uint32_t state_since_ms = 0;
  uint32_t last_update_ms = 0;
  uint32_t logical_tick = 0;
  bool display_ready = false;
  bool lora_ready = false;
  bool degraded_mode = false;
  bool self_test_active = false;
};

struct RemoteNodeStatus {
  uint8_t node_id = 0;
  NodeRole role = NodeRole::Point;
  NodeConnectivityState health = NodeConnectivityState::Unknown;
  bool online = false;
  bool ever_seen = false;
  bool degraded_mode = false;
  bool self_test_active = false;
  bool active_in_match = false;
  bool enabled_for_mode = false;
  Team owner = Team::None;
  ControlState state = ControlState::NEUTRAL_IDLE;
  Team active_team = Team::None;
  uint8_t capture_progress_percent = 0;
  uint16_t token_count = 0;
  uint32_t logical_tick = 0;
  uint32_t last_seen_ms = 0;
  uint32_t last_uptime_ms = 0;
  uint16_t last_sequence = 0;
  uint16_t config_revision = 0;
  GameModeType advertised_game_mode = GameModeType::Unknown;
  uint8_t advertised_active_node_count = 0;
  uint8_t last_message_type = 0;
  uint8_t flags = 0;
  uint8_t match_flags = 0;
};

struct NetworkHealthSummary {
  uint8_t configured_nodes = 0;
  uint8_t known_nodes = 0;
  uint8_t fresh_nodes = 0;
  uint8_t stale_nodes = 0;
  uint8_t offline_nodes = 0;
  uint8_t unknown_nodes = 0;
  bool local_transport_ready = false;
  bool distributed_enabled = false;
  bool degraded = false;
};

struct MatchProgress {
  uint32_t blue_hold_ms = 0;
  uint32_t red_hold_ms = 0;
  uint32_t rush_remaining_ms = 0;
  uint8_t rush_sectors_taken = 0;
  bool running = false;
  Team winner = Team::None;

  bool operator!=(const MatchProgress& other) const {
    return blue_hold_ms != other.blue_hold_ms || red_hold_ms != other.red_hold_ms ||
           rush_remaining_ms != other.rush_remaining_ms ||
           rush_sectors_taken != other.rush_sectors_taken ||
           running != other.running || winner != other.winner;
  }
};

struct GlobalMatchState {
  GameModeType game_mode = GameModeType::ESCALATION;
  MatchStateQuality global_quality = MatchStateQuality::Unknown;
  GlobalSuperiorityState superiority = GlobalSuperiorityState::None;
  Team superiority_owner = Team::None;
  Team winner = Team::None;
  MatchProgress progress{};
  uint32_t superiority_hold_elapsed_ms = 0;
  uint8_t pending_disable_target_node_id = constants::kInvalidNodeId;
  uint8_t active_node_count = 0;
  uint8_t effective_active_node_count = 0;
  uint8_t known_active_nodes = 0;
  uint8_t online_active_nodes = 0;
  uint8_t blue_owned_nodes = 0;
  uint8_t red_owned_nodes = 0;
  uint8_t neutral_nodes = 0;
  uint8_t disabled_nodes = 0;
  uint16_t blue_tickets_remaining = 0;
  uint16_t red_tickets_remaining = 0;
  uint8_t blue_drain_per_interval = 0;
  uint8_t red_drain_per_interval = 0;
  ObjectiveAvailability objective_availability[constants::kMaxNetworkNodes]{};
  bool degraded = false;
  bool local_node_active = false;
  bool local_node_capturable = true;
  bool organizer_present = false;
  bool config_mismatch_detected = false;
};

struct ModeSelectorState {
  bool active = false;
  bool confirmed = false;
  bool dirty = false;
  ModeSelectionField field = ModeSelectionField::GameMode;
  uint32_t activated_ms = 0;
  uint32_t last_input_ms = 0;
};

constexpr bool isOwnedState(const ControlState state) {
  return state == ControlState::BLUE_OWNED || state == ControlState::RED_OWNED;
}

constexpr bool isTokenDrainState(const ControlState state) {
  return isOwnedState(state) || state == ControlState::SIGNALING_CAPTURE_COMPLETE;
}

constexpr bool isProgressState(const ControlState state) {
  return state == ControlState::BLUE_CAPTURING || state == ControlState::RED_CAPTURING ||
         state == ControlState::BLUE_NEUTRALIZING || state == ControlState::RED_NEUTRALIZING;
}

constexpr Team activeTeamFromState(const ControlState state) {
  switch (state) {
    case ControlState::BLUE_CAPTURING:
    case ControlState::BLUE_NEUTRALIZING:
      return Team::Blue;
    case ControlState::RED_CAPTURING:
    case ControlState::RED_NEUTRALIZING:
      return Team::Red;
    default:
      return Team::None;
  }
}

constexpr uint8_t remoteIndexFromNodeId(const uint8_t node_id) {
  return node_id > 0 ? static_cast<uint8_t>(node_id - 1U) : 0U;
}

inline const char* teamShortName(const Team team) {
  switch (team) {
    case Team::Blue:
      return "B";
    case Team::Red:
      return "R";
    default:
      return "-";
  }
}

inline const char* teamLongName(const Team team) {
  switch (team) {
    case Team::Blue:
      return "BLUE";
    case Team::Red:
      return "RED";
    default:
      return "NONE";
  }
}

inline const char* nodeRoleShortName(const NodeRole role) {
  switch (role) {
    case NodeRole::Point:
      return "PT";
    case NodeRole::Organizer:
      return "ORG";
    case NodeRole::Observer:
      return "OBS";
    default:
      return "UNK";
  }
}

inline const char* controlStateShortName(const ControlState state) {
  switch (state) {
    case ControlState::NEUTRAL_IDLE:
      return "NTRL";
    case ControlState::BLUE_CAPTURING:
      return "BCAP";
    case ControlState::RED_CAPTURING:
      return "RCAP";
    case ControlState::BLUE_OWNED:
      return "BOWN";
    case ControlState::RED_OWNED:
      return "ROWN";
    case ControlState::BLUE_NEUTRALIZING:
      return "BNEU";
    case ControlState::RED_NEUTRALIZING:
      return "RNEU";
    case ControlState::SIGNALING_CAPTURE_COMPLETE:
      return "SIGN";
    case ControlState::ERROR_OR_DEGRADED_MODE:
      return "DEG";
    default:
      return "UNKN";
  }
}

inline const char* gameModeShortName(const GameModeType mode) {
  switch (mode) {
    case GameModeType::ESCALATION:
      return "ESCL";
    case GameModeType::CONQUEST_SUPERIORITY:
      return "CONQ";
    case GameModeType::KING_OF_THE_HILL:
      return "KOTH";
    case GameModeType::RUSH_OR_SECTOR:
      return "RUSH";
    case GameModeType::DATA_DOWNLOAD:
      return "DATA";
    case GameModeType::LOCAL_RELAY:
      return "RELE";
    case GameModeType::Unknown:
    default:
      return "UNK";
  }
}

constexpr bool gameModeUsesTicketDrain(const GameModeType mode) {
  return mode == GameModeType::CONQUEST_SUPERIORITY;
}

constexpr bool gameModeUsesMatchProgress(const GameModeType mode) {
  return mode == GameModeType::KING_OF_THE_HILL || mode == GameModeType::RUSH_OR_SECTOR;
}

inline const char* modeSelectionFieldShortName(const ModeSelectionField field) {
  switch (field) {
    case ModeSelectionField::GameMode:
      return "MODE";
    case ModeSelectionField::ActiveNodeCount:
      return "NODES";
    case ModeSelectionField::LocalNodeId:
      return "LOCAL";
    case ModeSelectionField::Confirm:
      return "SAVE";
    default:
      return "UNKN";
  }
}

inline const char* matchQualityShortName(const MatchStateQuality quality) {
  switch (quality) {
    case MatchStateQuality::Complete:
      return "OK";
    case MatchStateQuality::Partial:
      return "PART";
    case MatchStateQuality::Degraded:
      return "DEG";
    case MatchStateQuality::Unknown:
    default:
      return "UNK";
  }
}

constexpr bool objectiveAvailabilityAllowsCapture(const ObjectiveAvailability availability) {
  return availability != ObjectiveAvailability::Disabled;
}

inline const char* objectiveAvailabilityShortName(const ObjectiveAvailability availability) {
  switch (availability) {
    case ObjectiveAvailability::WarningDisable:
      return "WARN";
    case ObjectiveAvailability::Disabled:
      return "DIS";
    case ObjectiveAvailability::Active:
    default:
      return "ACT";
  }
}

inline const char* objectiveAvailabilityLongName(const ObjectiveAvailability availability) {
  switch (availability) {
    case ObjectiveAvailability::WarningDisable:
      return "WARNING";
    case ObjectiveAvailability::Disabled:
      return "DISABLED";
    case ObjectiveAvailability::Active:
    default:
      return "ACTIVE";
  }
}

inline ObjectiveAvailability objectiveAvailabilityForNode(const GlobalMatchState& state,
                                                          const uint8_t node_id) {
  if (node_id == constants::kInvalidNodeId || node_id > constants::kMaxNetworkNodes) {
    return ObjectiveAvailability::Active;
  }

  return state.objective_availability[remoteIndexFromNodeId(node_id)];
}

inline const char* superiorityShortName(const GlobalSuperiorityState superiority) {
  switch (superiority) {
    case GlobalSuperiorityState::Blue:
      return "B";
    case GlobalSuperiorityState::Red:
      return "R";
    case GlobalSuperiorityState::Contested:
      return "CT";
    case GlobalSuperiorityState::Degraded:
      return "DG";
    case GlobalSuperiorityState::None:
    default:
      return "-";
  }
}

inline bool remoteNodeIsReachable(const NodeConnectivityState health) {
  return health == NodeConnectivityState::Fresh || health == NodeConnectivityState::Stale;
}

inline const char* remoteHealthShortName(const NodeConnectivityState health) {
  switch (health) {
    case NodeConnectivityState::Fresh:
      return "ON";
    case NodeConnectivityState::Stale:
      return "ST";
    case NodeConnectivityState::Offline:
      return "OFF";
    case NodeConnectivityState::Unknown:
    default:
      return "UNK";
  }
}

}  // namespace iop
