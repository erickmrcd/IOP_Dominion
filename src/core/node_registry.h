#pragma once

#include <stddef.h>
#include <stdint.h>

#include "core/match_config.h"
#include "core/types.h"

namespace iop {

class NodeRegistry {
 public:
  void begin(uint8_t local_node_id, NodeRole local_role);
  bool update(const LocalNodeStatus& local_status, const MatchConfig& match_config,
              const RemoteNodeStatus* remote_statuses, size_t remote_count, uint32_t now_ms);

  const NodeRegistryEntry* entries() const;
  size_t entryCount() const;
  const NodeRegistrySummary& summary() const;
  const NodeRegistryEntry* entryById(uint8_t node_id) const;

 private:
  uint8_t local_node_id_ = 0;
  NodeRole local_role_ = NodeRole::Organizer;
  NodeRegistryEntry entries_[constants::kMaxNetworkNodes]{};
  NodeRegistrySummary summary_{};
};

}  // namespace iop
