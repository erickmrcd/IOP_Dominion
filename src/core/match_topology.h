#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

TopologyPreset defaultTopologyPreset(uint8_t active_node_count);
void rebuildMatchTopology(MatchConfig& match_config);

}  // namespace iop
