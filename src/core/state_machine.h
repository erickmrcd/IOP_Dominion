#pragma once

#include <stdint.h>

#include "core/events.h"
#include "core/game_parameters.h"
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
  void configure(const LocalGameParameters& parameters) { parameters_ = parameters; }
  void begin(LocalNodeStatus& status, uint32_t now_ms, Team owner = Team::None);
  StateTransitionResult handleEvent(const SystemEvent& event, uint32_t now_ms,
                                    LocalNodeStatus& status);
  StateTransitionResult tick(uint32_t now_ms, LocalNodeStatus& status);

 private:
  LocalGameParameters parameters_{};
  void enterState(ControlState next_state, uint32_t now_ms, LocalNodeStatus& status);
  uint8_t progressPercent(uint32_t elapsed_ms, uint32_t total_ms) const;
};

}  // namespace iop
