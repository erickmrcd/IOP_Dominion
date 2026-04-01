#include "core/node_registry.h"

#include <string.h>

namespace iop {

namespace {

const RemoteNodeStatus* findRemoteById(const RemoteNodeStatus* remote_statuses, const size_t remote_count,
                                       const uint8_t node_id) {
  if (remote_statuses == nullptr) {
    return nullptr;
  }

  for (size_t i = 0; i < remote_count; ++i) {
    if (remote_statuses[i].node_id == node_id) {
      return &remote_statuses[i];
    }
  }

  return nullptr;
}

}  // namespace

void NodeRegistry::begin(const uint8_t local_node_id, const NodeRole local_role) {
  local_node_id_ = local_node_id;
  local_role_ = local_role;
  memset(entries_, 0, sizeof(entries_));
  summary_ = NodeRegistrySummary{};
}

bool NodeRegistry::update(const LocalNodeStatus& local_status, const MatchConfig& match_config,
                          const RemoteNodeStatus* remote_statuses, const size_t remote_count,
                          const uint32_t now_ms) {
  NodeRegistryEntry next_entries[constants::kMaxNetworkNodes]{};
  NodeRegistrySummary next_summary{};
  next_summary.configured_nodes = match_config.active_node_count;

  for (uint8_t node_index = 0; node_index < constants::kMaxNetworkNodes; ++node_index) {
    const uint8_t node_id = static_cast<uint8_t>(node_index + 1U);
    NodeRegistryEntry& entry = next_entries[node_index];
    entry.node_id = node_id;
    entry.active_in_match = isNodeActiveInMatch(match_config, node_id);
    entry.enabled_for_mode = isNodeEnabledForMode(match_config, node_id);

    if (node_id == local_node_id_) {
      entry.role = local_role_;
      entry.known = true;
      entry.online = true;
      entry.ever_seen = true;
      entry.connectivity = NodeConnectivityState::Fresh;
      entry.reported_state = local_status.state;
      entry.owner = local_status.owner;
      entry.active_team = local_status.active_team;
      entry.capture_progress_percent = local_status.capture_progress_percent;
      entry.token_count = local_status.token_count;
      entry.last_seen_ms = now_ms;
      entry.freshness_ms = 0;
      entry.config_revision = match_config.config_revision;
      entry.degraded_mode = local_status.degraded_mode;
      entry.flags = 0;
    } else {
      const RemoteNodeStatus* remote = findRemoteById(remote_statuses, remote_count, node_id);
      const NodeDescriptor* descriptor = findNodeDescriptor(match_config.topology, node_id);
      entry.role = (remote != nullptr && remote->ever_seen) ? remote->role
                                                            : (descriptor != nullptr ? descriptor->role
                                                                                     : NodeRole::Point);
      if (remote != nullptr) {
        entry.known = remote->ever_seen || entry.active_in_match;
        entry.online = remote->online;
        entry.ever_seen = remote->ever_seen;
        entry.connectivity = remote->health;
        entry.reported_state = remote->state;
        entry.owner = remote->owner;
        entry.active_team = remote->active_team;
        entry.capture_progress_percent = remote->capture_progress_percent;
        entry.token_count = remote->token_count;
        entry.last_seen_ms = remote->last_seen_ms;
        entry.freshness_ms = remote->ever_seen ? (now_ms - remote->last_seen_ms) : 0U;
        entry.config_revision = remote->config_revision;
        entry.degraded_mode = remote->degraded_mode;
        entry.config_mismatch =
            remote->ever_seen && remote->config_revision != 0U &&
            remote->config_revision != match_config.config_revision;
        entry.flags = remote->flags;
      }
    }

    if (entry.role == NodeRole::Organizer) {
      ++next_summary.organizer_nodes;
    }

    if (entry.known || entry.active_in_match || node_id == local_node_id_) {
      ++next_summary.known_nodes;
    }

    if (node_id != local_node_id_) {
      switch (entry.connectivity) {
        case NodeConnectivityState::Fresh:
          ++next_summary.fresh_nodes;
          break;
        case NodeConnectivityState::Stale:
          ++next_summary.stale_nodes;
          break;
        case NodeConnectivityState::Offline:
          ++next_summary.offline_nodes;
          break;
        case NodeConnectivityState::Unknown:
        default:
          break;
      }
    }

    next_summary.config_mismatch_detected =
        next_summary.config_mismatch_detected || entry.config_mismatch;
  }

  next_summary.degraded = (next_summary.stale_nodes > 0U) || (next_summary.offline_nodes > 0U);

  bool changed = false;
  if (memcmp(entries_, next_entries, sizeof(entries_)) != 0) {
    memcpy(entries_, next_entries, sizeof(entries_));
    changed = true;
  }
  if (memcmp(&summary_, &next_summary, sizeof(summary_)) != 0) {
    summary_ = next_summary;
    changed = true;
  }
  return changed;
}

const NodeRegistryEntry* NodeRegistry::entries() const {
  return entries_;
}

size_t NodeRegistry::entryCount() const {
  return constants::kMaxNetworkNodes;
}

const NodeRegistrySummary& NodeRegistry::summary() const {
  return summary_;
}

const NodeRegistryEntry* NodeRegistry::entryById(const uint8_t node_id) const {
  if (node_id == constants::kInvalidNodeId || node_id > constants::kMaxNetworkNodes) {
    return nullptr;
  }
  return &entries_[remoteIndexFromNodeId(node_id)];
}

}  // namespace iop
