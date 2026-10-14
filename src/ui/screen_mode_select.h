#pragma once

#include <U8x8lib.h>

#include "core/types.h"

namespace iop {

void renderModeSelectScreen(U8X8& display, const MatchConfig& match_config,
                            const ModeSelectorState& selector_state, uint8_t mission_points);

}  // namespace iop
