#include "core/state_machine.h"

#include "config/game_config.h"

namespace iop {

void StateMachine::begin(LocalNodeStatus& status, const uint32_t now_ms) {
  status.owner = Team::None;
  enterState(ControlState::NEUTRAL_IDLE, now_ms, status);
}

StateTransitionResult StateMachine::update(const uint32_t now_ms, const ButtonSnapshot& buttons,
                                           LocalNodeStatus& status) {
  StateTransitionResult result;
  result.previous_state = status.state;
  result.previous_owner = status.owner;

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
      status.capture_progress_percent = progressPercent(elapsed, config::game::kCaptureHoldMs);

      if (!buttons.blue_pressed) {
        enterState(ControlState::NEUTRAL_IDLE, now_ms, status);
      } else if (elapsed >= config::game::kCaptureHoldMs) {
        status.owner = Team::Blue;
        enterState(ControlState::CAPTURE_COMPLETE_SIGNAL, now_ms, status);
        result.entered_capture_signal = true;
      }
      break;
    }

    case ControlState::RED_CAPTURING: {
      const uint32_t elapsed = now_ms - status.state_since_ms;
      status.capture_progress_percent = progressPercent(elapsed, config::game::kCaptureHoldMs);

      if (!buttons.red_pressed) {
        enterState(ControlState::NEUTRAL_IDLE, now_ms, status);
      } else if (elapsed >= config::game::kCaptureHoldMs) {
        status.owner = Team::Red;
        enterState(ControlState::CAPTURE_COMPLETE_SIGNAL, now_ms, status);
        result.entered_capture_signal = true;
      }
      break;
    }

    case ControlState::CAPTURE_COMPLETE_SIGNAL:
      status.capture_progress_percent = 100;
      if ((now_ms - status.state_since_ms) >= config::game::kCaptureCompleteSignalMs) {
        if (status.owner == Team::Blue) {
          enterState(ControlState::BLUE_OWNED, now_ms, status);
        } else if (status.owner == Team::Red) {
          enterState(ControlState::RED_OWNED, now_ms, status);
        } else {
          enterState(ControlState::NEUTRAL_IDLE, now_ms, status);
        }
      }
      break;

    case ControlState::BLUE_OWNED:
      status.owner = Team::Blue;
      status.active_team = Team::None;
      status.capture_progress_percent = 100;
      if (buttons.red_pressed && !buttons.blue_pressed) {
        enterState(ControlState::RED_NEUTRALIZING, now_ms, status);
      }
      break;

    case ControlState::RED_OWNED:
      status.owner = Team::Red;
      status.active_team = Team::None;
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
        result.returned_to_neutral = true;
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
        result.returned_to_neutral = true;
      }
      break;
    }
  }

  result.current_state = status.state;
  result.current_owner = status.owner;
  result.state_changed = result.previous_state != result.current_state;
  result.owner_changed = result.previous_owner != result.current_owner;
  return result;
}

void StateMachine::enterState(const ControlState next_state, const uint32_t now_ms,
                              LocalNodeStatus& status) {
  status.state = next_state;
  status.state_since_ms = now_ms;
  status.active_team = activeTeamFromState(next_state);

  switch (next_state) {
    case ControlState::NEUTRAL_IDLE:
      status.owner = Team::None;
      status.capture_progress_percent = 0;
      break;

    case ControlState::BLUE_CAPTURING:
      status.owner = Team::None;
      status.active_team = Team::Blue;
      status.capture_progress_percent = 0;
      break;

    case ControlState::RED_CAPTURING:
      status.owner = Team::None;
      status.active_team = Team::Red;
      status.capture_progress_percent = 0;
      break;

    case ControlState::BLUE_OWNED:
      status.owner = Team::Blue;
      status.active_team = Team::None;
      status.capture_progress_percent = 100;
      break;

    case ControlState::RED_OWNED:
      status.owner = Team::Red;
      status.active_team = Team::None;
      status.capture_progress_percent = 100;
      break;

    case ControlState::BLUE_NEUTRALIZING:
      status.owner = Team::Red;
      status.active_team = Team::Blue;
      status.capture_progress_percent = 0;
      break;

    case ControlState::RED_NEUTRALIZING:
      status.owner = Team::Blue;
      status.active_team = Team::Red;
      status.capture_progress_percent = 0;
      break;

    case ControlState::CAPTURE_COMPLETE_SIGNAL:
      status.active_team = Team::None;
      status.capture_progress_percent = 100;
      break;
  }
}

uint8_t StateMachine::progressPercent(const uint32_t elapsed_ms, const uint32_t total_ms) const {
  if (total_ms == 0U) {
    return 100U;
  }

  const uint32_t ratio = (elapsed_ms * 100UL) / total_ms;
  return ratio > 100UL ? 100U : static_cast<uint8_t>(ratio);
}

}  // namespace iop
