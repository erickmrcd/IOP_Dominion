#include "core/game_logic.h"

#include "config/node_config.h"

namespace iop {

void GameLogic::begin(const uint32_t now_ms) {
  const auto& node = config::node::current();
  begin(now_ms, {node.capture_hold_ms, node.neutralize_hold_ms,
                 node.token_duration_ms, node.total_tokens});
}

void GameLogic::begin(const uint32_t now_ms, const LocalGameParameters& parameters, const Team owner,
                      const CaptureControls controls) {
  parameters_ = parameters;
  capture_controls_ = controls;
  state_machine_.configure(parameters);
  token_system_.configure(parameters);
  local_status_.node_id = config::node::current().node_id;
  local_status_.role = config::node::current().role;
  ++local_status_.logical_tick;
  local_status_.last_update_ms = now_ms;
  local_status_.display_ready = false;
  local_status_.lora_ready = false;
  local_status_.degraded_mode = false;
  local_status_.self_test_active = false;

  state_machine_.begin(local_status_, now_ms, owner);
  token_system_.begin(local_status_, now_ms);

  broadcast_pending_ = true;
  capture_wait_release_ = false;
  last_event_ = SystemEvent{};
}

bool GameLogic::update(const uint32_t now_ms, const ButtonSnapshot& buttons, const uint16_t token_floor,
                       const bool capture_enabled) {
  last_event_ = SystemEvent{};
  bool local_changed = false;

  if (!capture_enabled || capture_wait_release_) {
    capture_wait_release_ = buttons.blue_pressed || buttons.red_pressed;
    if (isProgressState(local_status_.state))
      local_changed = dispatchEvent(SystemEventType::ButtonReleased, local_status_.active_team, now_ms);
  } else if (local_status_.state != ControlState::ERROR_OR_DEGRADED_MODE) {
    local_changed = processButtonEvents(buttons, now_ms) || local_changed;
    local_changed = processHoldEvents(buttons, now_ms) || local_changed;
  }

  local_changed = applyStateMachineResult(state_machine_.tick(now_ms, local_status_), now_ms) ||
                  local_changed;
  if (capture_enabled)
    local_changed = token_system_.update(now_ms, local_status_, token_floor) || local_changed;
  else token_system_.pause(now_ms);

  local_status_.last_update_ms = now_ms;

  if (local_changed) {
    ++local_status_.logical_tick;
    broadcast_pending_ = true;
  }

  return local_changed;
}

bool GameLogic::setSubsystemHealth(const bool display_ready, const bool lora_ready,
                                   const bool degraded_mode, const uint32_t now_ms) {
  if (local_status_.display_ready == display_ready && local_status_.lora_ready == lora_ready &&
      local_status_.degraded_mode == degraded_mode) {
    return false;
  }

  local_status_.display_ready = display_ready;
  local_status_.lora_ready = lora_ready;
  local_status_.degraded_mode = degraded_mode;

  local_status_.last_update_ms = now_ms;
  ++local_status_.logical_tick;
  broadcast_pending_ = true;
  last_event_ = SystemEvent{};
  return true;
}

bool GameLogic::setSelfTestActive(const bool active, const uint32_t now_ms) {
  if (local_status_.self_test_active == active) {
    return false;
  }

  local_status_.self_test_active = active;
  local_status_.last_update_ms = now_ms;
  ++local_status_.logical_tick;
  broadcast_pending_ = true;
  last_event_ = SystemEvent{};
  return true;
}

const LocalNodeStatus& GameLogic::localStatus() const {
  return local_status_;
}

OutputFrame GameLogic::buildOutputFrame() const {
  OutputFrame frame;

  switch (local_status_.state) {
    case ControlState::NEUTRAL_IDLE:
      break;

    case ControlState::BLUE_CAPTURING:
    case ControlState::BLUE_NEUTRALIZING:
      frame.blue_area_light_blink = true;
      break;

    case ControlState::RED_CAPTURING:
    case ControlState::RED_NEUTRALIZING:
      frame.red_area_light_blink = true;
      break;

    case ControlState::SIGNALING_CAPTURE_COMPLETE:
      if (local_status_.owner == Team::Blue) {
        frame.blue_area_light_blink = true;
      } else if (local_status_.owner == Team::Red) {
        frame.red_area_light_blink = true;
      }
      break;

    case ControlState::BLUE_OWNED:
      frame.blue_area_light_on = true;
      break;

    case ControlState::RED_OWNED:
      frame.red_area_light_on = true;
      break;

    case ControlState::ERROR_OR_DEGRADED_MODE:
      frame.blue_area_light_blink = true;
      frame.red_area_light_blink = true;
      break;
  }

  return frame;
}

BuzzerMode GameLogic::buzzerMode() const {
  if (local_status_.state == ControlState::SIGNALING_CAPTURE_COMPLETE) {
    return BuzzerMode::Constant;
  }

  if (local_status_.state == ControlState::ERROR_OR_DEGRADED_MODE) {
    return BuzzerMode::Pulse;
  }

  return isProgressState(local_status_.state) ? BuzzerMode::Pulse : BuzzerMode::Off;
}

const SystemEvent& GameLogic::lastEvent() const {
  return last_event_;
}

bool GameLogic::needsBroadcast() const {
  return broadcast_pending_;
}

void GameLogic::markBroadcastSent() {
  broadcast_pending_ = false;
}

bool GameLogic::applyStateMachineResult(const StateTransitionResult& transition,
                                        const uint32_t now_ms) {
  bool changed = transition.state_changed || transition.owner_changed;

  if (transition.entered_capture_signal) {
    last_event_.type = SystemEventType::CaptureCompleted;
    last_event_.timestamp_ms = now_ms;
    token_system_.reset(local_status_, now_ms);
    changed = true;
  }

  if (transition.returned_to_neutral) {
    last_event_.type = SystemEventType::NeutralizationCompleted;
    last_event_.timestamp_ms = now_ms;
    token_system_.reset(local_status_, now_ms);
    changed = true;
  }

  return changed;
}

bool GameLogic::dispatchEvent(const SystemEventType type, const Team team, const uint32_t now_ms,
                              const uint32_t value) {
  last_event_.type = type;
  last_event_.team = team;
  last_event_.source_node_id = local_status_.node_id;
  last_event_.timestamp_ms = now_ms;
  last_event_.value = value;
  return applyStateMachineResult(state_machine_.handleEvent(last_event_, now_ms, local_status_),
                                 now_ms);
}

bool GameLogic::processButtonEvents(const ButtonSnapshot& buttons, const uint32_t now_ms) {
  if (capture_controls_ == CaptureControls::AllowChallenge && local_status_.owner != Team::None) {
    const bool blue_attacks = local_status_.owner == Team::Red;
    const Team challenger = blue_attacks ? Team::Blue : Team::Red;
    const bool held = blue_attacks ? buttons.blue_pressed : buttons.red_pressed;
    if (isOwnedState(local_status_.state) && held)
      return dispatchEvent(SystemEventType::ButtonPressed, challenger, now_ms);
    if (isProgressState(local_status_.state) && !held)
      return dispatchEvent(SystemEventType::ButtonReleased, challenger, now_ms);
    return false;
  }

  bool changed = false;

  // El gesto de ambos controles cancela la accion local en curso.
  // Asi el selector puede abrirse aunque el escaneo detecte una tecla antes.
  if (buttons.blue_pressed && buttons.red_pressed) {
    if (local_status_.state == ControlState::BLUE_CAPTURING ||
        local_status_.state == ControlState::BLUE_NEUTRALIZING) {
      return dispatchEvent(SystemEventType::ButtonReleased, Team::Blue, now_ms);
    }
    if (local_status_.state == ControlState::RED_CAPTURING ||
        local_status_.state == ControlState::RED_NEUTRALIZING) {
      return dispatchEvent(SystemEventType::ButtonReleased, Team::Red, now_ms);
    }
    return false;
  }

  if (buttons.blue_edge_pressed && !buttons.red_pressed) {
    changed = dispatchEvent(SystemEventType::ButtonPressed, Team::Blue, now_ms) || changed;
  }
  if (buttons.red_edge_pressed && !buttons.blue_pressed) {
    changed = dispatchEvent(SystemEventType::ButtonPressed, Team::Red, now_ms) || changed;
  }
  if (buttons.blue_edge_released) {
    changed = dispatchEvent(SystemEventType::ButtonReleased, Team::Blue, now_ms) || changed;
  }
  if (buttons.red_edge_released) {
    changed = dispatchEvent(SystemEventType::ButtonReleased, Team::Red, now_ms) || changed;
  }

  return changed;
}

bool GameLogic::processHoldEvents(const ButtonSnapshot& buttons, const uint32_t now_ms) {
  if (local_status_.state == ControlState::BLUE_CAPTURING &&
      buttons.blue_held_ms >= parameters_.capture_hold_ms) {
    return dispatchEvent(SystemEventType::HoldThresholdReached, Team::Blue, now_ms,
                         buttons.blue_held_ms);
  }

  if (local_status_.state == ControlState::RED_CAPTURING &&
      buttons.red_held_ms >= parameters_.capture_hold_ms) {
    return dispatchEvent(SystemEventType::HoldThresholdReached, Team::Red, now_ms,
                         buttons.red_held_ms);
  }

  const bool blue_neutralizing = local_status_.state == ControlState::BLUE_NEUTRALIZING;
  if (blue_neutralizing || local_status_.state == ControlState::RED_NEUTRALIZING) {
    const uint32_t held_ms = capture_controls_ == CaptureControls::AllowChallenge
        ? now_ms - local_status_.state_since_ms
        : (blue_neutralizing ? buttons.blue_held_ms : buttons.red_held_ms);
    if (held_ms >= parameters_.neutralize_hold_ms)
      return dispatchEvent(SystemEventType::HoldThresholdReached,
                           blue_neutralizing ? Team::Blue : Team::Red, now_ms, held_ms);
  }

  return false;
}

}  // namespace iop
