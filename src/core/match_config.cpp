#include "core/match_config.h"

#include "config/feature_flags.h"
#include "config/game_config.h"
#include "config/node_config.h"

namespace iop {

namespace {

void rebuildTopology(MatchConfig& match_config) {
  match_config.topology = MatchTopology{};
  match_config.topology.node_count = constants::kMaxNetworkNodes;

  for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
    NodeDescriptor& node = match_config.topology.nodes[i];
    node.node_id = static_cast<uint8_t>(i + 1U);
    node.role = (node.node_id == config::node::kOrganizerNodeId) ? NodeRole::Organizer
                                                                 : NodeRole::Point;
    node.active = isNodeActiveInMatch(match_config, node.node_id);
    const bool territorial = match_config.game_mode != GameModeType::DATA_DOWNLOAD;
    node.capturable = node.active && territorial;
    node.enabled_for_mode = node.active && territorial;
    node.contributes_to_superiority = node.active && territorial;
    node.is_hill = false;
    node.is_base = false;
    node.sector_id = 0;
    node.depends_on_node_id = 0;
    node.linked_node_count = 0;

    if (node.active && match_config.game_mode == GameModeType::KING_OF_THE_HILL &&
        node.node_id == match_config.active_node_ids[0]) {
      node.is_hill = true;
      node.contributes_to_superiority = true;
    }
  }

  if (match_config.game_mode == GameModeType::RUSH_OR_SECTOR) {
    for (uint8_t i = 0; i < match_config.active_node_count; ++i) {
      const uint8_t node_id = match_config.active_node_ids[i];
      NodeDescriptor* node = findNodeDescriptor(match_config.topology, node_id);
      if (node == nullptr) {
        continue;
      }

      node->sector_id = static_cast<uint8_t>(i + 1U);
      node->contributes_to_superiority = false;
      if (i > 0) {
        node->depends_on_node_id = match_config.active_node_ids[i - 1U];
      }
      if ((i + 1U) < match_config.active_node_count) {
        node->linked_node_ids[0] = match_config.active_node_ids[i + 1U];
        node->linked_node_count = 1;
      }
    }
  } else if (match_config.game_mode == GameModeType::KING_OF_THE_HILL) {
    for (uint8_t i = 1; i < match_config.active_node_count; ++i) {
      NodeDescriptor* node =
          findNodeDescriptor(match_config.topology, match_config.active_node_ids[i]);
      if (node != nullptr) {
        node->contributes_to_superiority = false;
      }
    }
  }
}

}  // namespace

void buildDefaultMatchConfig(MatchConfig& match_config, const uint8_t local_node_id,
                             const NodeRole local_role) {
  match_config = MatchConfig{};
  match_config.game_mode = config::node::current().default_game_mode;
  match_config.local_node_id = local_node_id;
  match_config.local_node_role = local_role;
  match_config.active_node_count = config::node::current().default_active_node_count;
  match_config.small_map_threshold = config::node::current().small_map_threshold;
  match_config.superiority_hold_ms = config::node::current().superiority_hold_ms;
  match_config.disable_warning_ms = config::node::current().disable_warning_ms;
  match_config.initial_team_tickets = config::node::current().initial_team_tickets;
  match_config.current_blue_tickets = match_config.initial_team_tickets;
  match_config.current_red_tickets = match_config.initial_team_tickets;
  match_config.superiority_drain_step = config::node::current().superiority_drain_step;
  match_config.superiority_drain_interval_ms =
      config::node::current().superiority_drain_interval_ms;
  match_config.local_token_count = config::node::current().total_tokens;
  match_config.local_token_duration_ms = config::node::current().token_duration_ms;
  match_config.majority_threshold = 0;
  match_config.local_selection_enabled = config::flags::kEnableLocalModeSelector;
  match_config.organizer_present = false;
  match_config.config_locked = false;
  match_config.config_revision = 1;

  setActiveNodeCount(match_config, match_config.active_node_count);
}

bool setGameMode(MatchConfig& match_config, const GameModeType game_mode) {
  if (game_mode == GameModeType::Unknown || match_config.game_mode == game_mode) {
    return false;
  }

  match_config.game_mode = game_mode;
  rebuildTopology(match_config);
  return true;
}

bool setActiveNodeCount(MatchConfig& match_config, uint8_t active_node_count) {
  if (active_node_count == 0U) {
    active_node_count = 1U;
  }
  if (active_node_count > config::node::maxActiveNodes()) {
    active_node_count = config::node::maxActiveNodes();
  }

  const bool changed = match_config.active_node_count != active_node_count;
  match_config.active_node_count = active_node_count;
  for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
    match_config.active_node_ids[i] = (i < active_node_count)
        ? (config::node::kFieldProfile ? config::node::fieldNodeId(i)
                                      : static_cast<uint8_t>(i + 1U)) : 0U;
  }

  if (active_node_count == 1 && match_config.local_node_role == NodeRole::Point &&
      match_config.local_node_id >= 1 && match_config.local_node_id <= constants::kMaxNetworkNodes) {
    match_config.active_node_ids[0] = match_config.local_node_id;
  }
  match_config.majority_threshold = majorityThreshold(match_config);
  rebuildTopology(match_config);
  return changed;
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

uint8_t majorityThresholdForCount(uint8_t active_node_count) {
  if (active_node_count == 0U) {
    return 0U;
  }

  return static_cast<uint8_t>((active_node_count / 2U) + 1U);
}

uint8_t majorityThreshold(const MatchConfig& match_config) {
  return majorityThresholdForCount(match_config.active_node_count);
}

}  // namespace iop
