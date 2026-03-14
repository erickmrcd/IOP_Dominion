#include "core/token_system.h"

#include "config/game_config.h"

namespace iop {

void TokenSystem::begin(LocalNodeStatus& status, const uint32_t now_ms) {
  reset(status, now_ms);
}

void TokenSystem::reset(LocalNodeStatus& status, const uint32_t now_ms) {
  status.token_count = config::game::kDefaultTotalTokens;
  last_token_tick_ms_ = now_ms;
}

bool TokenSystem::update(const uint32_t now_ms, LocalNodeStatus& status) {
  if (!isTokenDrainState(status.state) || status.owner == Team::None) {
    last_token_tick_ms_ = now_ms;
    return false;
  }

  if (status.token_count == 0U) {
    last_token_tick_ms_ = now_ms;
    return false;
  }

  bool changed = false;
  while ((now_ms - last_token_tick_ms_) >= config::game::kTokenDurationMs &&
         status.token_count > 0U) {
    --status.token_count;
    last_token_tick_ms_ += config::game::kTokenDurationMs;
    changed = true;
  }

  return changed;
}

}  // namespace iop
