#include "core/game_logic.h"

#include "config/game_config.h"
#include "config/node_config.h"

namespace iop {

void GameLogic::begin(const uint32_t now_ms) {
  local_status_.node_id = config::node::current().node_id;
  local_status_.role = config::node::current().role;
  local_status_.logical_tick = 1;
  local_status_.last_update_ms = now_ms;
  local_status_.display_ready = false;
  local_status_.lora_ready = false;
  local_status_.degraded_mode = false;
  local_status_.self_test_active = false;

  state_machine_.begin(local_status_, now_ms);
  token_system_.begin(local_status_, now_ms);
  initializeRemoteTable();

  broadcast_pending_ = true;
  last_event_ = SystemEvent{};
}

bool GameLogic::update(const uint32_t now_ms, const ButtonSnapshot& buttons) {
  const bool remote_changed = expireRemoteNodes(now_ms);
  bool local_changed = false;

  if (local_status_.state != ControlState::ERROR_OR_DEGRADED_MODE) {
    local_changed = processButtonEvents(buttons, now_ms) || local_changed;
    local_changed = processHoldEvents(buttons, now_ms) || local_changed;
  }

  local_changed = applyStateMachineResult(state_machine_.tick(now_ms, local_status_), now_ms) ||
                  local_changed;
  local_changed = token_system_.update(now_ms, local_status_) || local_changed;

  local_status_.last_update_ms = now_ms;

  if (local_changed) {
    ++local_status_.logical_tick;
    broadcast_pending_ = true;
  }

  return local_changed || remote_changed;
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

  if (degraded_mode) {
    local_status_.state = ControlState::ERROR_OR_DEGRADED_MODE;
    local_status_.active_team = Team::None;
    local_status_.capture_progress_percent = 0;
    local_status_.state_since_ms = now_ms;
  } else if (local_status_.state == ControlState::ERROR_OR_DEGRADED_MODE) {
    state_machine_.begin(local_status_, now_ms);
    token_system_.reset(local_status_, now_ms);
  }

  local_status_.last_update_ms = now_ms;
  ++local_status_.logical_tick;
  broadcast_pending_ = true;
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
  return true;
}

void GameLogic::applyIncomingPacket(const StatePacket& packet, const uint32_t now_ms) {
  if (packet.node_id == local_status_.node_id || packet.node_id == constants::kInvalidNodeId ||
      packet.node_id > constants::kMaxNetworkNodes) {
    return;
  }

  if (packet.message_type != static_cast<uint8_t>(MessageType::STATE_SNAPSHOT) &&
      packet.message_type != static_cast<uint8_t>(MessageType::HEARTBEAT) &&
      packet.message_type != static_cast<uint8_t>(MessageType::HELLO) &&
      packet.message_type != static_cast<uint8_t>(MessageType::SELF_TEST_PING)) {
    return;
  }

  RemoteNodeStatus* slot = remoteSlot(packet.node_id);
  if (slot == nullptr) {
    return;
  }

  if (slot->online && packet.logical_tick < slot->logical_tick) {
    return;
  }

  slot->node_id = packet.node_id;
  slot->online = true;
  slot->degraded_mode = protocolFlagSet(packet.flags, kFlagDegradedMode);
  slot->self_test_active = protocolFlagSet(packet.flags, kFlagSelfTestActive);
  slot->owner = static_cast<Team>(packet.owner_state);
  slot->state = static_cast<ControlState>(packet.control_state);
  slot->capture_progress_percent = packet.capture_progress;
  slot->token_count = packet.token_count;
  slot->logical_tick = packet.logical_tick;
  slot->last_seen_ms = now_ms;

  last_event_.type = SystemEventType::RemoteStateReceived;
  last_event_.source_node_id = packet.node_id;
  last_event_.timestamp_ms = now_ms;
}

const LocalNodeStatus& GameLogic::localStatus() const {
  return local_status_;
}

const RemoteNodeStatus* GameLogic::remoteStatuses() const {
  return remote_statuses_;
}

size_t GameLogic::remoteStatusCount() const {
  return constants::kMaxNetworkNodes;
}

StatusLedFrame GameLogic::buildStatusLedFrame() const {
  StatusLedFrame frame;

  switch (local_status_.state) {
    case ControlState::NEUTRAL_IDLE:
      break;

    case ControlState::BLUE_CAPTURING:
    case ControlState::BLUE_NEUTRALIZING:
      frame.blue_blink = true;
      break;

    case ControlState::RED_CAPTURING:
    case ControlState::RED_NEUTRALIZING:
      frame.red_blink = true;
      break;

    case ControlState::SIGNALING_CAPTURE_COMPLETE:
      frame.blue_on = (local_status_.owner == Team::Blue);
      frame.red_on = (local_status_.owner == Team::Red);
      break;

    case ControlState::BLUE_OWNED:
      frame.blue_on = true;
      break;

    case ControlState::RED_OWNED:
      frame.red_on = true;
      break;

    case ControlState::ERROR_OR_DEGRADED_MODE:
      frame.blue_blink = true;
      frame.red_blink = true;
      break;
  }

  return frame;
}

OutputFrame GameLogic::buildOutputFrame() const {
  OutputFrame frame;

  switch (local_status_.state) {
    case ControlState::NEUTRAL_IDLE:
      frame.blue_button_light_on = true;
      frame.red_button_light_on = true;
      break;

    case ControlState::BLUE_CAPTURING:
    case ControlState::BLUE_NEUTRALIZING:
      frame.red_button_light_on = true;
      frame.blue_button_light_blink = true;
      frame.blue_area_light_blink = true;
      break;

    case ControlState::RED_CAPTURING:
    case ControlState::RED_NEUTRALIZING:
      frame.blue_button_light_on = true;
      frame.red_button_light_blink = true;
      frame.red_area_light_blink = true;
      break;

    case ControlState::SIGNALING_CAPTURE_COMPLETE:
      if (local_status_.owner == Team::Blue) {
        frame.blue_button_light_on = true;
        frame.blue_area_light_blink = true;
      } else if (local_status_.owner == Team::Red) {
        frame.red_button_light_on = true;
        frame.red_area_light_blink = true;
      }
      break;

    case ControlState::BLUE_OWNED:
      frame.blue_button_light_on = true;
      frame.blue_area_light_on = true;
      break;

    case ControlState::RED_OWNED:
      frame.red_button_light_on = true;
      frame.red_area_light_on = true;
      break;

    case ControlState::ERROR_OR_DEGRADED_MODE:
      frame.blue_button_light_blink = true;
      frame.red_button_light_blink = true;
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
  bool changed = false;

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
      buttons.blue_held_ms >= config::node::current().capture_hold_ms) {
    return dispatchEvent(SystemEventType::HoldThresholdReached, Team::Blue, now_ms,
                         buttons.blue_held_ms);
  }

  if (local_status_.state == ControlState::RED_CAPTURING &&
      buttons.red_held_ms >= config::node::current().capture_hold_ms) {
    return dispatchEvent(SystemEventType::HoldThresholdReached, Team::Red, now_ms,
                         buttons.red_held_ms);
  }

  if (local_status_.state == ControlState::BLUE_NEUTRALIZING &&
      buttons.blue_held_ms >= config::node::current().neutralize_hold_ms) {
    return dispatchEvent(SystemEventType::HoldThresholdReached, Team::Blue, now_ms,
                         buttons.blue_held_ms);
  }

  if (local_status_.state == ControlState::RED_NEUTRALIZING &&
      buttons.red_held_ms >= config::node::current().neutralize_hold_ms) {
    return dispatchEvent(SystemEventType::HoldThresholdReached, Team::Red, now_ms,
                         buttons.red_held_ms);
  }

  return false;
}

void GameLogic::initializeRemoteTable() {
  for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
    remote_statuses_[i].node_id = static_cast<uint8_t>(i + 1U);
    remote_statuses_[i].online = false;
    remote_statuses_[i].degraded_mode = false;
    remote_statuses_[i].self_test_active = false;
    remote_statuses_[i].owner = Team::None;
    remote_statuses_[i].state = ControlState::NEUTRAL_IDLE;
    remote_statuses_[i].capture_progress_percent = 0;
    remote_statuses_[i].token_count = 0;
    remote_statuses_[i].logical_tick = 0;
    remote_statuses_[i].last_seen_ms = 0;
  }
}

bool GameLogic::expireRemoteNodes(const uint32_t now_ms) {
  bool changed = false;

  for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
    if (remote_statuses_[i].node_id == local_status_.node_id) {
      continue;
    }

    if (remote_statuses_[i].online &&
        (now_ms - remote_statuses_[i].last_seen_ms) > config::game::kRemoteTimeoutMs) {
      remote_statuses_[i].online = false;
      last_event_.type = SystemEventType::CommTimeout;
      last_event_.source_node_id = remote_statuses_[i].node_id;
      last_event_.timestamp_ms = now_ms;
      changed = true;
    }
  }

  return changed;
}

RemoteNodeStatus* GameLogic::remoteSlot(const uint8_t node_id) {
  if (node_id == constants::kInvalidNodeId || node_id > constants::kMaxNetworkNodes) {
    return nullptr;
  }

  return &remote_statuses_[remoteIndexFromNodeId(node_id)];
}

}  // namespace iop
