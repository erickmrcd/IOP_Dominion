#include "core/state_machine.h"

#include "config/game_config.h"

namespace iop {

void StateMachine::begin(LocalNodeStatus& status, const uint32_t now_ms) {
  enterState(ControlState::NEUTRAL_IDLE, now_ms, status);
}

StateTransitionResult StateMachine::update(const uint32_t now_ms, const ButtonSnapshot& buttons,
                                           LocalNodeStatus& status) {
  StateTransitionResult result;
  result.previous_state = status.state;

  switch (status.state) {
    case ControlState::NEUTRAL_IDLE:
      if (buttons.blue_pressed && !buttons.red_pressed) {
        enterState(ControlState::BLUE_CAPTURING, now_ms, status);
      } else if (buttons.red_pressed && !buttons.blue_pressed) {
        enterState(ControlState::RED_CAPTURING, now_ms, status);
      }
      break;

    case ControlState::BLUE_CAPTURING: {
      const uint32_t elapsed = now_ms - status.state_since_ms;
      status.capture_progress_percent =
          progressPercent(elapsed, config::game::kInitialCaptureHoldMs);

      if (!buttons.blue_pressed) {
        enterState(ControlState::NEUTRAL_IDLE, now_ms, status);
      } else if (elapsed >= config::game::kInitialCaptureHoldMs) {
        enterState(ControlState::BLUE_OWNED, now_ms, status);
        result.entered_owned_state = true;
      }
      break;
    }

    case ControlState::RED_CAPTURING: {
      const uint32_t elapsed = now_ms - status.state_since_ms;
      status.capture_progress_percent =
          progressPercent(elapsed, config::game::kInitialCaptureHoldMs);

      if (!buttons.red_pressed) {
        enterState(ControlState::NEUTRAL_IDLE, now_ms, status);
      } else if (elapsed >= config::game::kInitialCaptureHoldMs) {
        enterState(ControlState::RED_OWNED, now_ms, status);
        result.entered_owned_state = true;
      }
      break;
    }

    case ControlState::BLUE_OWNED:
      status.capture_progress_percent = 100;
      if (buttons.red_pressed && !buttons.blue_pressed) {
        enterState(ControlState::RED_NEUTRALIZING, now_ms, status);
      }
      break;

    case ControlState::RED_OWNED:
      status.capture_progress_percent = 100;
      if (buttons.blue_pressed && !buttons.red_pressed) {
        enterState(ControlState::BLUE_NEUTRALIZING, now_ms, status);
      }
      break;

    case ControlState::BLUE_NEUTRALIZING: {
      const uint32_t elapsed = now_ms - status.state_since_ms;
      status.capture_progress_percent =
          progressPercent(elapsed, config::game::kNeutralizeHoldMs);

      if (!buttons.blue_pressed) {
        enterState(ControlState::RED_OWNED, now_ms, status);
      } else if (elapsed >= config::game::kNeutralizeHoldMs) {
        enterState(ControlState::NEUTRAL_IDLE, now_ms, status);
        result.neutralization_completed = true;
      }
      break;
    }

    case ControlState::RED_NEUTRALIZING: {
      const uint32_t elapsed = now_ms - status.state_since_ms;
      status.capture_progress_percent =
          progressPercent(elapsed, config::game::kNeutralizeHoldMs);

      if (!buttons.red_pressed) {
        enterState(ControlState::BLUE_OWNED, now_ms, status);
      } else if (elapsed >= config::game::kNeutralizeHoldMs) {
        enterState(ControlState::NEUTRAL_IDLE, now_ms, status);
        result.neutralization_completed = true;
      }
      break;
    }
  }

  result.current_state = status.state;
  result.state_changed = result.previous_state != result.current_state;
  return result;
}

void StateMachine::enterState(const ControlState next_state, const uint32_t now_ms,
                              LocalNodeStatus& status) {
  status.state = next_state;
  status.owner = ownerFromState(next_state);
  status.active_team = activeTeamFromState(next_state);
  status.state_since_ms = now_ms;
  status.capture_progress_percent = isOwnedState(next_state) ? 100 : 0;
}

uint8_t StateMachine::progressPercent(const uint32_t elapsed_ms, const uint32_t total_ms) const {
  if (total_ms == 0) {
    return 100;
  }

  const uint32_t ratio = (elapsed_ms * 100UL) / total_ms;
  return ratio > 100UL ? 100U : static_cast<uint8_t>(ratio);
}

}  // namespace iop

