#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

struct StateTransitionResult {
  bool state_changed = false;
  bool entered_owned_state = false;
  bool neutralization_completed = false;
  ControlState previous_state = ControlState::NEUTRAL_IDLE;
  ControlState current_state = ControlState::NEUTRAL_IDLE;
};

class StateMachine {
 public:
  void begin(LocalNodeStatus& status, uint32_t now_ms);
  StateTransitionResult update(uint32_t now_ms, const ButtonSnapshot& buttons,
                               LocalNodeStatus& status);

 private:
  void enterState(ControlState next_state, uint32_t now_ms, LocalNodeStatus& status);
  uint8_t progressPercent(uint32_t elapsed_ms, uint32_t total_ms) const;
};

}  // namespace iop

