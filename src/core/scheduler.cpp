#include "core/scheduler.h"

#include "config/game_config.h"

namespace iop {

void Scheduler::begin(const uint32_t now_ms) {
  last_input_ms_ = now_ms;
  last_logic_ms_ = now_ms;
  last_display_ms_ = now_ms;
  last_heartbeat_ms_ = now_ms;
}

ScheduleFlags Scheduler::update(const uint32_t now_ms) {
  ScheduleFlags flags;
  flags.input_tick = intervalElapsed(now_ms, config::game::kInputPollMs, last_input_ms_);
  flags.logic_tick = intervalElapsed(now_ms, config::game::kLogicTickMs, last_logic_ms_);
  flags.display_tick =
      intervalElapsed(now_ms, config::game::kDisplayRefreshMs, last_display_ms_);
  flags.heartbeat_tick =
      intervalElapsed(now_ms, config::game::kHeartbeatIntervalMs, last_heartbeat_ms_);
  return flags;
}

bool Scheduler::intervalElapsed(const uint32_t now_ms, const uint32_t interval_ms,
                                uint32_t& last_tick_ms) {
  if ((now_ms - last_tick_ms) < interval_ms) {
    return false;
  }

  last_tick_ms = now_ms;
  return true;
}

}  // namespace iop
