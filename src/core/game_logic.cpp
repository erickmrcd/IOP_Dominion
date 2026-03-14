#include "core/game_logic.h"

#include "config/game_config.h"
#include "config/node_config.h"

namespace iop {

void GameLogic::begin(const uint32_t now_ms) {
  local_status_.node_id = config::node::kNodeId;
  local_status_.role = config::node::kNodeRole;
  local_status_.logical_tick = 1;
  local_status_.last_update_ms = now_ms;

  state_machine_.begin(local_status_, now_ms);
  token_system_.begin(local_status_, now_ms);
  initializeRemoteTable();

  broadcast_requested_ = true;
}

bool GameLogic::update(const uint32_t now_ms, const ButtonSnapshot& buttons) {
  expireRemoteNodes(now_ms);

  const StateTransitionResult transition = state_machine_.update(now_ms, buttons, local_status_);
  bool changed = transition.state_changed;

  if (transition.entered_owned_state) {
    token_system_.reset(local_status_, now_ms);
    domination_buzzer_until_ms_ = now_ms + config::game::kDominationBuzzerMs;
    changed = true;
  }

  if (token_system_.update(now_ms, local_status_)) {
    changed = true;
  }

  local_status_.last_update_ms = now_ms;

  if (changed) {
    ++local_status_.logical_tick;
    broadcast_requested_ = true;
  }

  return changed;
}

void GameLogic::applyIncomingPacket(const LoRaPacket& packet, const uint32_t now_ms) {
  if (packet.node_id == local_status_.node_id || packet.node_id == kInvalidNodeId ||
      packet.node_id > kMaxNetworkNodes) {
    return;
  }

  RemoteNodeStatus* slot = remoteSlot(packet.node_id);
  if (slot == nullptr) {
    return;
  }

  slot->node_id = packet.node_id;
  slot->online = true;
  slot->owner = static_cast<Team>(packet.owner_state);
  slot->state = static_cast<ControlState>(packet.control_state);
  slot->capture_progress_percent = packet.capture_progress;
  slot->token_count = packet.token_count;
  slot->logical_tick = packet.logical_tick;
  slot->last_seen_ms = now_ms;
}

const LocalNodeStatus& GameLogic::localStatus() const {
  return local_status_;
}

const RemoteNodeStatus* GameLogic::remoteStatuses() const {
  return remote_statuses_;
}

size_t GameLogic::remoteStatusCount() const {
  return kMaxNetworkNodes;
}

OutputFrame GameLogic::buildOutputFrame() const {
  OutputFrame frame;

  switch (local_status_.state) {
    case ControlState::NEUTRAL_IDLE:
      frame.blue_button_light = true;
      frame.red_button_light = true;
      break;

    case ControlState::BLUE_CAPTURING:
    case ControlState::BLUE_NEUTRALIZING:
      frame.red_button_light = true;
      frame.blue_strip_blink = true;
      break;

    case ControlState::RED_CAPTURING:
    case ControlState::RED_NEUTRALIZING:
      frame.blue_button_light = true;
      frame.red_strip_blink = true;
      break;

    case ControlState::BLUE_OWNED:
      frame.blue_strip = true;
      break;

    case ControlState::RED_OWNED:
      frame.red_strip = true;
      break;
  }

  return frame;
}

BuzzerMode GameLogic::buzzerMode(const uint32_t now_ms) const {
  if (now_ms < domination_buzzer_until_ms_) {
    return BuzzerMode::Constant;
  }

  return isProgressState(local_status_.state) ? BuzzerMode::Pulse : BuzzerMode::Off;
}

bool GameLogic::consumeBroadcastFlag() {
  const bool value = broadcast_requested_;
  broadcast_requested_ = false;
  return value;
}

void GameLogic::initializeRemoteTable() {
  for (uint8_t i = 0; i < kMaxNetworkNodes; ++i) {
    remote_statuses_[i].node_id = static_cast<uint8_t>(i + 1U);
    remote_statuses_[i].online = false;
    remote_statuses_[i].owner = Team::None;
    remote_statuses_[i].state = ControlState::NEUTRAL_IDLE;
    remote_statuses_[i].capture_progress_percent = 0;
    remote_statuses_[i].token_count = 0;
    remote_statuses_[i].logical_tick = 0;
    remote_statuses_[i].last_seen_ms = 0;
  }
}

void GameLogic::expireRemoteNodes(const uint32_t now_ms) {
  for (uint8_t i = 0; i < kMaxNetworkNodes; ++i) {
    if (remote_statuses_[i].node_id == local_status_.node_id) {
      continue;
    }

    if (remote_statuses_[i].online &&
        (now_ms - remote_statuses_[i].last_seen_ms) > config::game::kRemoteTimeoutMs) {
      remote_statuses_[i].online = false;
    }
  }
}

RemoteNodeStatus* GameLogic::remoteSlot(const uint8_t node_id) {
  if (node_id == kInvalidNodeId || node_id > kMaxNetworkNodes) {
    return nullptr;
  }

  return &remote_statuses_[remoteIndexFromNodeId(node_id)];
}

}  // namespace iop

