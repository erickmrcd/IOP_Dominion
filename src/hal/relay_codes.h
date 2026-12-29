#pragma once

#include "core/local_relay.h"

namespace iop {
uint32_t conquestCode(const ConquestConfig& match, Team team, uint8_t source,
                      uint8_t destination, uint8_t relay);
}  // namespace iop
