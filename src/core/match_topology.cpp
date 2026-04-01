#include "core/match_topology.h"

#include "config/node_config.h"
#include "core/match_config.h"

namespace iop {

TopologyPreset defaultTopologyPreset(const uint8_t active_node_count) {
  if (active_node_count <= 2U) {
    return TopologyPreset::Linear;
  }
  if (active_node_count == 3U) {
    return TopologyPreset::Triangle;
  }
  return TopologyPreset::HubAndSpoke;
}

void rebuildMatchTopology(MatchConfig& match_config) {
  match_config.topology = MatchTopology{};
  match_config.topology.node_count = constants::kMaxNetworkNodes;

  for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
    NodeDescriptor& node = match_config.topology.nodes[i];
    node.node_id = static_cast<uint8_t>(i + 1U);
    node.role = (node.node_id == config::node::kOrganizerNodeId) ? NodeRole::Organizer
                                                                 : NodeRole::Point;
    node.active = isNodeActiveInMatch(match_config, node.node_id);
    node.capturable = node.active;
    node.enabled_for_mode = node.active;
    node.contributes_to_superiority = node.active;
    node.is_hill = false;
    node.is_base = false;
    node.sector_id = 0;
    node.depends_on_node_id = 0;
    node.linked_node_count = 0;
  }

  switch (match_config.topology_preset) {
    case TopologyPreset::HubAndSpoke:
      if (match_config.active_node_count > 0U) {
        const uint8_t hub_node_id = match_config.active_node_ids[0];
        NodeDescriptor* hub = findNodeDescriptor(match_config.topology, hub_node_id);
        if (hub != nullptr) {
          hub->is_base = true;
        }
        for (uint8_t i = 1; i < match_config.active_node_count; ++i) {
          NodeDescriptor* node =
              findNodeDescriptor(match_config.topology, match_config.active_node_ids[i]);
          if (node == nullptr || hub == nullptr) {
            continue;
          }
          node->depends_on_node_id = hub_node_id;
          node->linked_node_ids[0] = hub_node_id;
          node->linked_node_count = 1;
        }
      }
      break;

    case TopologyPreset::Triangle:
      for (uint8_t i = 0; i < match_config.active_node_count; ++i) {
        NodeDescriptor* node =
            findNodeDescriptor(match_config.topology, match_config.active_node_ids[i]);
        if (node == nullptr) {
          continue;
        }
        const uint8_t next_index =
            static_cast<uint8_t>((i + 1U) % match_config.active_node_count);
        node->linked_node_ids[0] = match_config.active_node_ids[next_index];
        node->linked_node_count = (match_config.active_node_count > 1U) ? 1U : 0U;
      }
      break;

    case TopologyPreset::Custom:
      break;

    case TopologyPreset::Linear:
    case TopologyPreset::Unknown:
    default:
      for (uint8_t i = 0; i < match_config.active_node_count; ++i) {
        const uint8_t node_id = match_config.active_node_ids[i];
        NodeDescriptor* node = findNodeDescriptor(match_config.topology, node_id);
        if (node == nullptr) {
          continue;
        }
        if (i > 0U) {
          node->depends_on_node_id = match_config.active_node_ids[i - 1U];
        }
        if ((i + 1U) < match_config.active_node_count) {
          node->linked_node_ids[0] = match_config.active_node_ids[i + 1U];
          node->linked_node_count = 1;
        }
      }
      break;
  }

  if (match_config.game_mode == GameModeType::KING_OF_THE_HILL &&
      match_config.active_node_count > 0U) {
    const uint8_t hill_id = match_config.active_node_ids[0];
    NodeDescriptor* hill = findNodeDescriptor(match_config.topology, hill_id);
    if (hill != nullptr) {
      hill->is_hill = true;
      hill->contributes_to_superiority = true;
    }
    for (uint8_t i = 1; i < match_config.active_node_count; ++i) {
      NodeDescriptor* node =
          findNodeDescriptor(match_config.topology, match_config.active_node_ids[i]);
      if (node != nullptr) {
        node->contributes_to_superiority = false;
      }
    }
  } else if (match_config.game_mode == GameModeType::RUSH_OR_SECTOR) {
    for (uint8_t i = 0; i < match_config.active_node_count; ++i) {
      NodeDescriptor* node =
          findNodeDescriptor(match_config.topology, match_config.active_node_ids[i]);
      if (node == nullptr) {
        continue;
      }
      node->sector_id = static_cast<uint8_t>(i + 1U);
      node->contributes_to_superiority = false;
      node->depends_on_node_id = (i > 0U) ? match_config.active_node_ids[i - 1U] : 0U;
    }
  }

  match_config.majority_threshold = majorityThreshold(match_config);
}

}  // namespace iop
