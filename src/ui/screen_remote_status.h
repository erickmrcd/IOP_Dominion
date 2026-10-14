#pragma once

#include <stddef.h>

#include <U8x8lib.h>

#include "core/types.h"

namespace iop {

void renderRemoteStatusScreen(U8X8& display, const LocalNodeStatus& local_status,
                              const NetworkHealthSummary& network_summary,
                              const MatchConfig& match_config,
                              const GlobalMatchState& global_match_state,
                              const RemoteNodeStatus* remote_statuses, size_t remote_count);

}  // namespace iop
