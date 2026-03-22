#include "core/scheduler.h"

#include "config/app_config.h"
#include "config/game_config.h"
#include "config/node_config.h"

namespace iop {

void Scheduler::begin(const uint32_t now_ms) {
  last_input_ms_ = now_ms;
  last_logic_ms_ = now_ms;
  last_display_ms_ = now_ms;
  last_radio_poll_ms_ = now_ms;
  last_remote_review_ms_ = now_ms;
  last_global_match_ms_ = now_ms;
  last_selector_ms_ = now_ms;
  last_heartbeat_ms_ = now_ms;
}

ScheduleFlags Scheduler::update(const uint32_t now_ms) {
  ScheduleFlags flags;
  flags.input_tick = intervalElapsed(now_ms, config::game::kInputPollMs, last_input_ms_);
  flags.logic_tick = intervalElapsed(now_ms, config::game::kLogicTickMs, last_logic_ms_);
  flags.display_tick =
      intervalElapsed(now_ms, config::game::kDisplayRefreshMs, last_display_ms_);
  flags.radio_poll_tick =
      intervalElapsed(now_ms, config::app::kLoRaPollMs, last_radio_poll_ms_);
  flags.remote_review_tick =
      intervalElapsed(now_ms, config::app::kRemoteStateReviewMs, last_remote_review_ms_);
  flags.global_match_tick =
      intervalElapsed(now_ms, config::app::kGlobalMatchUpdateMs, last_global_match_ms_);
  flags.selector_tick =
      intervalElapsed(now_ms, config::app::kModeSelectorPollMs, last_selector_ms_);
  flags.heartbeat_tick =
      intervalElapsed(now_ms, config::node::current().distributed.heartbeat_interval_ms,
                      last_heartbeat_ms_);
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
