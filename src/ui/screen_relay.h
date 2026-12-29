#pragma once

#include <U8x8lib.h>
#include "core/local_relay.h"

namespace iop {
void renderRelayScreen(U8X8& display, const LocalNodeStatus& status, const LocalRelay& relay,
                       uint32_t now_ms);
}  // namespace iop
