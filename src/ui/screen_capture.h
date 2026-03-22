#pragma once

#include <U8x8lib.h>

#include "core/types.h"

namespace iop {

void renderCaptureScreen(U8X8& display, const LocalNodeStatus& status,
                         const NetworkHealthSummary& network_summary,
                         const MatchConfig& match_config,
                         const GlobalMatchState& global_match_state);

}  // namespace iop
