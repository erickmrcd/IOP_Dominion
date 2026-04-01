#include "core/control_session.h"

namespace iop {

namespace {

bool applyChanged(bool changed, MatchConfig& draft_config, const MatchConfig& active_config,
                  uint32_t now_ms, ControlSessionSnapshot& snapshot) {
  if (!changed) {
    return false;
  }

  snapshot.last_local_edit_ms = now_ms;
  snapshot.has_pending_changes = true;
  draft_config.lifecycle_state = MatchLifecycleState::Configuring;
  snapshot.active_config = active_config;
  snapshot.draft_config = draft_config;
  snapshot.observer_only = draft_config.observer_only_mode;
  snapshot.control_messages_enabled = draft_config.organizer_control_enabled;
  snapshot.config_push_enabled = draft_config.config_push_enabled;
  snapshot.sync_state = snapshot.observer_only ? ControlSyncState::ObserverOnly
                                               : ControlSyncState::DraftDirty;
  return true;
}

}  // namespace

void ControlSession::begin(const uint8_t local_node_id, const NodeRole local_role,
                           const MatchConfig& initial_config, const uint32_t now_ms) {
  local_node_id_ = local_node_id;
  local_role_ = local_role;
  active_config_ = initial_config;
  draft_config_ = initial_config;
  next_control_sequence_ = 0;

  snapshot_ = ControlSessionSnapshot{};
  snapshot_.active_config = active_config_;
  snapshot_.draft_config = draft_config_;
  snapshot_.applied_locally = true;
  snapshot_.observer_only = draft_config_.observer_only_mode;
  snapshot_.control_messages_enabled = draft_config_.organizer_control_enabled;
  snapshot_.config_push_enabled = draft_config_.config_push_enabled;
  snapshot_.sync_state =
      snapshot_.observer_only ? ControlSyncState::ObserverOnly : ControlSyncState::LocalOnly;
  snapshot_.last_local_edit_ms = now_ms;
}

bool ControlSession::selectGameMode(const GameModeType game_mode, const uint32_t now_ms) {
  return applyChanged(setGameMode(draft_config_, game_mode), draft_config_, active_config_, now_ms,
                      snapshot_);
}

bool ControlSession::setActiveNodeCount(const uint8_t active_node_count, const uint32_t now_ms) {
  return applyChanged(iop::setActiveNodeCount(draft_config_, active_node_count), draft_config_,
                      active_config_, now_ms, snapshot_);
}

bool ControlSession::toggleActiveNode(const uint8_t node_id, const uint32_t now_ms) {
  return applyChanged(setActiveNodeEnabled(draft_config_, node_id,
                                           !isNodeActiveInMatch(draft_config_, node_id)),
                      draft_config_, active_config_, now_ms, snapshot_);
}

bool ControlSession::cycleTopologyPreset(const int8_t delta, const uint32_t now_ms) {
  return applyChanged(setTopologyPreset(draft_config_,
                                        shiftedTopologyPreset(draft_config_.topology_preset, delta)),
                      draft_config_, active_config_, now_ms, snapshot_);
}

bool ControlSession::setInitialTeamTickets(const uint16_t tickets, const uint32_t now_ms) {
  return applyChanged(iop::setInitialTeamTickets(draft_config_, tickets), draft_config_,
                      active_config_, now_ms, snapshot_);
}

bool ControlSession::setRoundTimeLimitSeconds(const uint16_t seconds, const uint32_t now_ms) {
  return applyChanged(iop::setRoundTimeLimitSeconds(draft_config_, seconds), draft_config_,
                      active_config_, now_ms, snapshot_);
}

bool ControlSession::setObserverOnly(const bool enabled, const uint32_t now_ms) {
  if (!applyChanged(iop::setObserverOnlyMode(draft_config_, enabled), draft_config_, active_config_,
                    now_ms, snapshot_)) {
    return false;
  }
  snapshot_.observer_only = draft_config_.observer_only_mode;
  return true;
}

bool ControlSession::setOrganizerControlEnabled(const bool enabled, const uint32_t now_ms) {
  if (!applyChanged(iop::setOrganizerControlEnabled(draft_config_, enabled), draft_config_,
                    active_config_, now_ms, snapshot_)) {
    return false;
  }
  snapshot_.control_messages_enabled = draft_config_.organizer_control_enabled;
  return true;
}

bool ControlSession::setConfigPushEnabled(const bool enabled, const uint32_t now_ms) {
  if (!applyChanged(iop::setConfigPushEnabled(draft_config_, enabled), draft_config_,
                    active_config_, now_ms, snapshot_)) {
    return false;
  }
  snapshot_.config_push_enabled = draft_config_.config_push_enabled;
  return true;
}

bool ControlSession::applyDraftLocal(const uint32_t now_ms) {
  if (!snapshot_.has_pending_changes) {
    return false;
  }

  bumpMatchConfigRevision(draft_config_);
  active_config_ = draft_config_;
  active_config_.organizer_present = true;
  active_config_.lifecycle_state = MatchLifecycleState::Ready;
  draft_config_ = active_config_;

  snapshot_.has_pending_changes = false;
  snapshot_.applied_locally = true;
  snapshot_.active_config = active_config_;
  snapshot_.draft_config = draft_config_;
  snapshot_.observer_only = active_config_.observer_only_mode;
  snapshot_.control_messages_enabled = active_config_.organizer_control_enabled;
  snapshot_.config_push_enabled = active_config_.config_push_enabled;
  snapshot_.sync_state =
      snapshot_.observer_only ? ControlSyncState::ObserverOnly : ControlSyncState::LocalOnly;
  snapshot_.last_local_edit_ms = now_ms;
  return true;
}

bool ControlSession::discardDraft(const uint32_t now_ms) {
  if (!snapshot_.has_pending_changes) {
    return false;
  }

  draft_config_ = active_config_;
  snapshot_.has_pending_changes = false;
  snapshot_.active_config = active_config_;
  snapshot_.draft_config = draft_config_;
  snapshot_.observer_only = draft_config_.observer_only_mode;
  snapshot_.control_messages_enabled = draft_config_.organizer_control_enabled;
  snapshot_.config_push_enabled = draft_config_.config_push_enabled;
  snapshot_.sync_state =
      snapshot_.observer_only ? ControlSyncState::ObserverOnly : ControlSyncState::LocalOnly;
  snapshot_.last_local_edit_ms = now_ms;
  return true;
}

bool ControlSession::requestConfigPush(const uint32_t now_ms) {
  if (snapshot_.observer_only || !snapshot_.control_messages_enabled ||
      !snapshot_.config_push_enabled) {
    return false;
  }
  snapshot_.config_push_requested = true;
  snapshot_.last_push_request_ms = now_ms;
  snapshot_.sync_state =
      snapshot_.observer_only ? ControlSyncState::ObserverOnly : ControlSyncState::PendingBroadcast;
  return true;
}

bool ControlSession::requestMatchStart(const uint32_t now_ms) {
  if (snapshot_.observer_only || !snapshot_.control_messages_enabled ||
      !active_config_.allow_match_control) {
    return false;
  }
  active_config_.lifecycle_state = MatchLifecycleState::Running;
  draft_config_.lifecycle_state = active_config_.lifecycle_state;
  snapshot_.active_config = active_config_;
  snapshot_.draft_config = draft_config_;
  snapshot_.match_start_requested = true;
  snapshot_.last_push_request_ms = now_ms;
  snapshot_.sync_state =
      snapshot_.observer_only ? ControlSyncState::ObserverOnly : ControlSyncState::PendingBroadcast;
  return true;
}

bool ControlSession::requestMatchStop(const uint32_t now_ms) {
  if (snapshot_.observer_only || !snapshot_.control_messages_enabled ||
      !active_config_.allow_match_control) {
    return false;
  }
  active_config_.lifecycle_state = MatchLifecycleState::Stopped;
  draft_config_.lifecycle_state = active_config_.lifecycle_state;
  snapshot_.active_config = active_config_;
  snapshot_.draft_config = draft_config_;
  snapshot_.match_stop_requested = true;
  snapshot_.last_push_request_ms = now_ms;
  snapshot_.sync_state =
      snapshot_.observer_only ? ControlSyncState::ObserverOnly : ControlSyncState::PendingBroadcast;
  return true;
}

bool ControlSession::requestMatchReset(const uint32_t now_ms) {
  if (snapshot_.observer_only || !snapshot_.control_messages_enabled ||
      !active_config_.allow_match_control) {
    return false;
  }
  active_config_.lifecycle_state = MatchLifecycleState::ResetPending;
  draft_config_.lifecycle_state = active_config_.lifecycle_state;
  snapshot_.active_config = active_config_;
  snapshot_.draft_config = draft_config_;
  snapshot_.match_reset_requested = true;
  snapshot_.last_push_request_ms = now_ms;
  snapshot_.sync_state =
      snapshot_.observer_only ? ControlSyncState::ObserverOnly : ControlSyncState::PendingBroadcast;
  return true;
}

bool ControlSession::consumePendingControlMessage(PendingControlMessage& pending_message,
                                                  const uint32_t now_ms) {
  const MessageType message_type = nextPendingControlType();
  if (snapshot_.observer_only || !snapshot_.control_messages_enabled ||
      message_type == MessageType::PING) {
    return false;
  }

  ++next_control_sequence_;
  const MatchConfig& source_config =
      snapshot_.has_pending_changes ? draft_config_ : active_config_;
  pending_message.message_type = message_type;
  pending_message.packet =
      makeOrganizerControlPacket(source_config, message_type, local_node_id_, local_role_,
                                 next_control_sequence_, message_type == MessageType::CONFIG_PUSH);

  if (message_type == MessageType::CONFIG_PUSH) {
    snapshot_.config_push_requested = false;
  } else if (message_type == MessageType::MATCH_START) {
    snapshot_.match_start_requested = false;
  } else if (message_type == MessageType::MATCH_STOP) {
    snapshot_.match_stop_requested = false;
  } else if (message_type == MessageType::MATCH_RESET) {
    snapshot_.match_reset_requested = false;
  }

  snapshot_.last_push_request_ms = now_ms;
  snapshot_.sync_state =
      snapshot_.observer_only ? ControlSyncState::ObserverOnly : ControlSyncState::AwaitingAck;
  return true;
}

void ControlSession::acknowledgeControlPlaceholder(const uint32_t now_ms) {
  snapshot_.sync_state =
      snapshot_.observer_only ? ControlSyncState::ObserverOnly : ControlSyncState::LocalOnly;
  snapshot_.last_push_request_ms = now_ms;
}

const MatchConfig& ControlSession::activeConfig() const {
  return active_config_;
}

const MatchConfig& ControlSession::draftConfig() const {
  return draft_config_;
}

const ControlSessionSnapshot& ControlSession::snapshot() const {
  return snapshot_;
}

void ControlSession::markDraftDirty(const uint32_t now_ms) {
  snapshot_.has_pending_changes = true;
  snapshot_.last_local_edit_ms = now_ms;
  snapshot_.sync_state =
      snapshot_.observer_only ? ControlSyncState::ObserverOnly : ControlSyncState::DraftDirty;
}

void ControlSession::refreshSnapshot() {
  snapshot_.active_config = active_config_;
  snapshot_.draft_config = draft_config_;
  snapshot_.observer_only = draft_config_.observer_only_mode;
  snapshot_.control_messages_enabled = draft_config_.organizer_control_enabled;
  snapshot_.config_push_enabled = draft_config_.config_push_enabled;
}

MessageType ControlSession::nextPendingControlType() const {
  if (snapshot_.config_push_requested) {
    return MessageType::CONFIG_PUSH;
  }
  if (snapshot_.match_start_requested) {
    return MessageType::MATCH_START;
  }
  if (snapshot_.match_stop_requested) {
    return MessageType::MATCH_STOP;
  }
  if (snapshot_.match_reset_requested) {
    return MessageType::MATCH_RESET;
  }
  return MessageType::PING;
}

TopologyPreset ControlSession::shiftedTopologyPreset(const TopologyPreset current,
                                                     const int8_t delta) {
  static constexpr TopologyPreset kOrder[] = {TopologyPreset::Linear, TopologyPreset::HubAndSpoke,
                                              TopologyPreset::Triangle, TopologyPreset::Custom};
  int8_t current_index = 0;
  for (int8_t i = 0; i < static_cast<int8_t>(sizeof(kOrder) / sizeof(kOrder[0])); ++i) {
    if (kOrder[i] == current) {
      current_index = i;
      break;
    }
  }

  int8_t next_index = static_cast<int8_t>(current_index + delta);
  if (next_index < 0) {
    next_index = 0;
  }
  if (next_index >= static_cast<int8_t>(sizeof(kOrder) / sizeof(kOrder[0]))) {
    next_index = static_cast<int8_t>((sizeof(kOrder) / sizeof(kOrder[0])) - 1U);
  }
  return kOrder[next_index];
}

}  // namespace iop
