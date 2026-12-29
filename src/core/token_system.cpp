#include "core/token_system.h"

#include "config/node_config.h"

namespace iop {

void TokenSystem::begin(LocalNodeStatus& status, const uint32_t now_ms) {
  reset(status, now_ms);
}

void TokenSystem::reset(LocalNodeStatus& status, const uint32_t now_ms) {
  status.token_count = parameters_.total_tokens;
  last_token_tick_ms_ = now_ms;
}

bool TokenSystem::update(const uint32_t now_ms, LocalNodeStatus& status, const uint16_t floor) {
  if (!isTokenDrainState(status.state) || status.owner == Team::None) {
    last_token_tick_ms_ = now_ms;
    return false;
  }

  if (status.token_count <= floor) {
    last_token_tick_ms_ = now_ms;
    return false;
  }

  bool changed = false;
  while ((now_ms - last_token_tick_ms_) >= parameters_.token_duration_ms &&
         status.token_count > floor) {
    --status.token_count;
    last_token_tick_ms_ += parameters_.token_duration_ms;
    changed = true;
  }
  if (status.token_count == floor) last_token_tick_ms_ = now_ms;

  return changed;
}

}  // namespace iop
