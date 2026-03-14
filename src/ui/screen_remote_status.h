#pragma once

#include <stddef.h>
#include <stdint.h>

#include <LiquidCrystal_I2C.h>

#include "core/types.h"

namespace iop {

void renderRemoteStatusScreen(LiquidCrystal_I2C& display, const RemoteNodeStatus* remote_statuses,
                              size_t remote_count, uint8_t current_node_id);

}  // namespace iop

