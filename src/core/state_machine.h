#pragma once

#include <stdint.h>

#include "core/events.h"
#include "core/types.h"

namespace iop {

struct StateTransitionResult {
  bool state_changed = false;
  bool owner_changed = false;
  bool entered_capture_signal = false;
  bool returned_to_neutral = false;
  ControlState previous_state = ControlState::NEUTRAL_IDLE;
  ControlState current_state = ControlState::NEUTRAL_IDLE;
  Team previous_owner = Team::None;
  Team current_owner = Team::None;
};

class StateMachine {
 public:
  void begin(LocalNodeStatus& status, uint32_t now_ms);
  void setLocalTiming(uint32_t capture_hold_ms, uint32_t neutralize_hold_ms);
  StateTransitionResult handleEvent(const SystemEvent& event, uint32_t now_ms,
                                    LocalNodeStatus& status);
  StateTransitionResult tick(uint32_t now_ms, LocalNodeStatus& status);

 private:
  void enterState(ControlState next_state, uint32_t now_ms, LocalNodeStatus& status);
  uint8_t progressPercent(uint32_t elapsed_ms, uint32_t total_ms) const;
  uint32_t capture_hold_ms_ = 0;
  uint32_t neutralize_hold_ms_ = 0;
};

}  // namespace iop
