#pragma once

#include <stdint.h>

namespace iop {

struct ScheduleFlags {
  bool input_tick = false;
  bool logic_tick = false;
  bool display_tick = false;
  bool radio_poll_tick = false;
  bool remote_review_tick = false;
  bool global_match_tick = false;
  bool selector_tick = false;
  bool heartbeat_tick = false;
};

class Scheduler {
 public:
  void begin(uint32_t now_ms);
  ScheduleFlags update(uint32_t now_ms);

 private:
  bool intervalElapsed(uint32_t now_ms, uint32_t interval_ms, uint32_t& last_tick_ms);

  uint32_t last_input_ms_ = 0;
  uint32_t last_logic_ms_ = 0;
  uint32_t last_display_ms_ = 0;
  uint32_t last_radio_poll_ms_ = 0;
  uint32_t last_remote_review_ms_ = 0;
  uint32_t last_global_match_ms_ = 0;
  uint32_t last_selector_ms_ = 0;
  uint32_t last_heartbeat_ms_ = 0;
};

}  // namespace iop
