#include "core/match_config.h"

#include "config/feature_flags.h"
#include "config/game_config.h"
#include "config/node_config.h"
#include "core/match_topology.h"

namespace iop {

void buildDefaultMatchConfig(MatchConfig& match_config, const uint8_t local_node_id,
                             const NodeRole local_role) {
  match_config = MatchConfig{};
  match_config.game_mode = config::node::current().default_game_mode;
  match_config.local_node_id = local_node_id;
  match_config.local_node_role = local_role;
  match_config.active_node_count = config::node::current().default_active_node_count;
  match_config.topology_preset = defaultTopologyPreset(match_config.active_node_count);
  match_config.lifecycle_state = MatchLifecycleState::Configuring;
  match_config.initial_team_tickets = config::node::current().initial_team_tickets;
  match_config.current_blue_tickets = match_config.initial_team_tickets;
  match_config.current_red_tickets = match_config.initial_team_tickets;
  match_config.superiority_drain_step = config::node::current().superiority_drain_step;
  match_config.superiority_drain_interval_ms =
      config::node::current().superiority_drain_interval_ms;
  match_config.local_token_count = config::node::current().total_tokens;
  match_config.local_token_duration_ms = config::node::current().token_duration_ms;
  match_config.majority_threshold = 0;
  match_config.preparation_time_seconds = config::node::current().default_preparation_seconds;
  match_config.round_time_limit_seconds = config::node::current().default_round_time_limit_seconds;
  match_config.reset_grace_seconds = 15;
  match_config.local_selection_enabled = config::flags::kEnableLocalModeSelector;
  match_config.organizer_present = (local_role == NodeRole::Organizer);
  match_config.config_locked = false;
  match_config.observer_only_mode = config::node::current().observer_only_default;
  match_config.organizer_control_enabled =
      config::node::current().control_messages_default_enabled;
  match_config.config_push_enabled = config::node::current().config_push_placeholder_default;
  match_config.allow_match_control = true;
  match_config.config_revision = 1;

  setActiveNodeCount(match_config, match_config.active_node_count);
}

bool setGameMode(MatchConfig& match_config, const GameModeType game_mode) {
  if (game_mode == GameModeType::Unknown || match_config.game_mode == game_mode) {
    return false;
  }

  match_config.game_mode = game_mode;
  rebuildMatchTopology(match_config);
  return true;
}

bool setActiveNodeCount(MatchConfig& match_config, uint8_t active_node_count) {
  if (active_node_count == 0U) {
    active_node_count = 1U;
  }
  if (active_node_count > constants::kMaxNetworkNodes) {
    active_node_count = constants::kMaxNetworkNodes;
  }

  const bool changed = match_config.active_node_count != active_node_count;
  match_config.active_node_count = active_node_count;
  for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
    match_config.active_node_ids[i] = (i < active_node_count) ? static_cast<uint8_t>(i + 1U) : 0U;
  }

  match_config.topology_preset = defaultTopologyPreset(match_config.active_node_count);
  match_config.majority_threshold = majorityThreshold(match_config);
  rebuildMatchTopology(match_config);
  return changed;
}

bool setActiveNodeEnabled(MatchConfig& match_config, const uint8_t node_id, const bool enabled) {
  if (node_id == constants::kInvalidNodeId || node_id > constants::kMaxNetworkNodes) {
    return false;
  }

  bool already_active = isNodeActiveInMatch(match_config, node_id);
  if (already_active == enabled) {
    return false;
  }

  uint8_t next_ids[constants::kMaxNetworkNodes]{};
  uint8_t next_count = 0;
  for (uint8_t i = 0; i < match_config.active_node_count; ++i) {
    const uint8_t active_id = match_config.active_node_ids[i];
    if (active_id == node_id) {
      continue;
    }
    next_ids[next_count++] = active_id;
  }

  if (enabled && next_count < constants::kMaxNetworkNodes) {
    next_ids[next_count++] = node_id;
  }

  if (next_count == 0U) {
    next_ids[next_count++] = 1U;
  }

  match_config.active_node_count = next_count;
  for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
    match_config.active_node_ids[i] = next_ids[i];
  }
  match_config.majority_threshold = majorityThreshold(match_config);
  match_config.topology_preset = defaultTopologyPreset(match_config.active_node_count);
  rebuildMatchTopology(match_config);
  return true;
}

bool setTopologyPreset(MatchConfig& match_config, const TopologyPreset topology_preset) {
  if (topology_preset == TopologyPreset::Unknown || match_config.topology_preset == topology_preset) {
    return false;
  }

  match_config.topology_preset = topology_preset;
  rebuildMatchTopology(match_config);
  return true;
}

bool setInitialTeamTickets(MatchConfig& match_config, const uint16_t tickets) {
  if (match_config.initial_team_tickets == tickets) {
    return false;
  }

  match_config.initial_team_tickets = tickets;
  match_config.current_blue_tickets = tickets;
  match_config.current_red_tickets = tickets;
  return true;
}

bool setRoundTimeLimitSeconds(MatchConfig& match_config, const uint16_t seconds) {
  if (seconds == 0U || match_config.round_time_limit_seconds == seconds) {
    return false;
  }

  match_config.round_time_limit_seconds = seconds;
  return true;
}

bool setPreparationTimeSeconds(MatchConfig& match_config, const uint16_t seconds) {
  if (match_config.preparation_time_seconds == seconds) {
    return false;
  }

  match_config.preparation_time_seconds = seconds;
  return true;
}

bool setObserverOnlyMode(MatchConfig& match_config, const bool observer_only) {
  if (match_config.observer_only_mode == observer_only) {
    return false;
  }

  match_config.observer_only_mode = observer_only;
  return true;
}

bool setOrganizerControlEnabled(MatchConfig& match_config, const bool enabled) {
  if (match_config.organizer_control_enabled == enabled) {
    return false;
  }

  match_config.organizer_control_enabled = enabled;
  return true;
}

bool setConfigPushEnabled(MatchConfig& match_config, const bool enabled) {
  if (match_config.config_push_enabled == enabled) {
    return false;
  }

  match_config.config_push_enabled = enabled;
  return true;
}

bool setLifecycleState(MatchConfig& match_config, const MatchLifecycleState lifecycle_state) {
  if (match_config.lifecycle_state == lifecycle_state) {
    return false;
  }

  match_config.lifecycle_state = lifecycle_state;
  return true;
}

bool bumpMatchConfigRevision(MatchConfig& match_config) {
  ++match_config.config_revision;
  if (match_config.config_revision == 0U) {
    match_config.config_revision = 1U;
  }
  return true;
}

const NodeDescriptor* findNodeDescriptor(const MatchTopology& topology, const uint8_t node_id) {
  if (node_id == constants::kInvalidNodeId || node_id > constants::kMaxNetworkNodes) {
    return nullptr;
  }

  return &topology.nodes[remoteIndexFromNodeId(node_id)];
}

NodeDescriptor* findNodeDescriptor(MatchTopology& topology, const uint8_t node_id) {
  if (node_id == constants::kInvalidNodeId || node_id > constants::kMaxNetworkNodes) {
    return nullptr;
  }

  return &topology.nodes[remoteIndexFromNodeId(node_id)];
}

bool isNodeActiveInMatch(const MatchConfig& match_config, const uint8_t node_id) {
  for (uint8_t i = 0; i < match_config.active_node_count; ++i) {
    if (match_config.active_node_ids[i] == node_id) {
      return true;
    }
  }

  return false;
}

bool isNodeEnabledForMode(const MatchConfig& match_config, const uint8_t node_id) {
  const NodeDescriptor* node = findNodeDescriptor(match_config.topology, node_id);
  return node != nullptr && node->enabled_for_mode;
}

uint8_t majorityThreshold(const MatchConfig& match_config) {
  return static_cast<uint8_t>((match_config.active_node_count / 2U) + 1U);
}

}  // namespace iop
