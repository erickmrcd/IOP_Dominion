#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

void buildDefaultMatchConfig(MatchConfig& config, uint8_t local_node_id, NodeRole local_role);
bool setGameMode(MatchConfig& config, GameModeType game_mode);
bool setActiveNodeCount(MatchConfig& config, uint8_t active_node_count);
bool bumpMatchConfigRevision(MatchConfig& config);

const NodeDescriptor* findNodeDescriptor(const MatchTopology& topology, uint8_t node_id);
NodeDescriptor* findNodeDescriptor(MatchTopology& topology, uint8_t node_id);
bool isNodeActiveInMatch(const MatchConfig& config, uint8_t node_id);
bool isNodeEnabledForMode(const MatchConfig& config, uint8_t node_id);
uint8_t majorityThresholdForCount(uint8_t active_node_count);
uint8_t majorityThreshold(const MatchConfig& config);

}  // namespace iop
