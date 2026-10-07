#include "core/state_machine.h"

#include "config/game_config.h"
#include "config/node_config.h"

namespace iop {

void StateMachine::begin(LocalNodeStatus& status, const uint32_t now_ms) {
  setLocalTiming(config::node::current().capture_hold_ms, config::node::current().neutralize_hold_ms);
  status.owner = Team::None;
  enterState(ControlState::NEUTRAL_IDLE, now_ms, status);
}

void StateMachine::setLocalTiming(uint32_t capture_hold_ms, uint32_t neutralize_hold_ms) {
  capture_hold_ms_ = capture_hold_ms;
  neutralize_hold_ms_ = neutralize_hold_ms;
}

StateTransitionResult StateMachine::handleEvent(const SystemEvent& event, const uint32_t now_ms,
                                                LocalNodeStatus& status) {
  StateTransitionResult result;
  result.previous_state = status.state;
  result.previous_owner = status.owner;
  result.current_state = status.state;
  result.current_owner = status.owner;

  if (status.state == ControlState::ERROR_OR_DEGRADED_MODE) {
    return result;
  }

  switch (event.type) {
    case SystemEventType::ButtonPressed:
      if (status.state == ControlState::NEUTRAL_IDLE) {
        if (event.team == Team::Blue) {
          enterState(ControlState::BLUE_CAPTURING, now_ms, status);
        } else if (event.team == Team::Red) {
          enterState(ControlState::RED_CAPTURING, now_ms, status);
        }
      } else if (status.state == ControlState::BLUE_OWNED && event.team == Team::Red) {
        enterState(ControlState::RED_NEUTRALIZING, now_ms, status);
      } else if (status.state == ControlState::RED_OWNED && event.team == Team::Blue) {
        enterState(ControlState::BLUE_NEUTRALIZING, now_ms, status);
      }
      break;

    case SystemEventType::ButtonReleased:
      if (status.state == ControlState::BLUE_CAPTURING && event.team == Team::Blue) {
        enterState(ControlState::NEUTRAL_IDLE, now_ms, status);
      } else if (status.state == ControlState::RED_CAPTURING && event.team == Team::Red) {
        enterState(ControlState::NEUTRAL_IDLE, now_ms, status);
      } else if (status.state == ControlState::BLUE_NEUTRALIZING && event.team == Team::Blue) {
        enterState(ControlState::RED_OWNED, now_ms, status);
      } else if (status.state == ControlState::RED_NEUTRALIZING && event.team == Team::Red) {
        enterState(ControlState::BLUE_OWNED, now_ms, status);
      }
      break;

    case SystemEventType::HoldThresholdReached:
      if (status.state == ControlState::BLUE_CAPTURING && event.team == Team::Blue) {
        status.owner = Team::Blue;
        enterState(ControlState::SIGNALING_CAPTURE_COMPLETE, now_ms, status);
        result.entered_capture_signal = true;
      } else if (status.state == ControlState::RED_CAPTURING && event.team == Team::Red) {
        status.owner = Team::Red;
        enterState(ControlState::SIGNALING_CAPTURE_COMPLETE, now_ms, status);
        result.entered_capture_signal = true;
      } else if (status.state == ControlState::BLUE_NEUTRALIZING &&
                 event.team == Team::Blue) {
        enterState(ControlState::NEUTRAL_IDLE, now_ms, status);
        result.returned_to_neutral = true;
      } else if (status.state == ControlState::RED_NEUTRALIZING && event.team == Team::Red) {
        enterState(ControlState::NEUTRAL_IDLE, now_ms, status);
        result.returned_to_neutral = true;
      }
      break;

    case SystemEventType::CaptureCompleted:
    case SystemEventType::NeutralizationCompleted:
    case SystemEventType::SelfTestModeRequested:
    case SystemEventType::None:
      break;
  }

  result.current_state = status.state;
  result.current_owner = status.owner;
  result.state_changed = result.previous_state != result.current_state;
  result.owner_changed = result.previous_owner != result.current_owner;
  return result;
}

StateTransitionResult StateMachine::tick(const uint32_t now_ms, LocalNodeStatus& status) {
  StateTransitionResult result;
  result.previous_state = status.state;
  result.previous_owner = status.owner;

  switch (status.state) {
    case ControlState::BLUE_CAPTURING:
      status.capture_progress_percent =
          progressPercent(now_ms - status.state_since_ms, capture_hold_ms_);
      break;

    case ControlState::RED_CAPTURING:
      status.capture_progress_percent =
          progressPercent(now_ms - status.state_since_ms, capture_hold_ms_);
      break;

    case ControlState::BLUE_NEUTRALIZING:
      status.capture_progress_percent = progressPercent(now_ms - status.state_since_ms,
                                                       neutralize_hold_ms_);
      break;

    case ControlState::RED_NEUTRALIZING:
      status.capture_progress_percent = progressPercent(now_ms - status.state_since_ms,
                                                       neutralize_hold_ms_);
      break;

    case ControlState::SIGNALING_CAPTURE_COMPLETE:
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

    case ControlState::NEUTRAL_IDLE:
      status.capture_progress_percent = 0;
      break;

    case ControlState::BLUE_OWNED:
    case ControlState::RED_OWNED:
      status.capture_progress_percent = 100;
      break;

    case ControlState::ERROR_OR_DEGRADED_MODE:
      status.capture_progress_percent = 0;
      break;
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

    case ControlState::SIGNALING_CAPTURE_COMPLETE:
      status.active_team = Team::None;
      status.capture_progress_percent = 100;
      break;

    case ControlState::ERROR_OR_DEGRADED_MODE:
      status.active_team = Team::None;
      status.capture_progress_percent = 0;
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
