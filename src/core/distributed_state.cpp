#include "core/distributed_state.h"

#include "config/feature_flags.h"
#include "config/node_config.h"

namespace iop {

namespace {

bool packetCarriesDifferentConfig(const RemoteNodeStatus& slot, const StatePacket& packet) {
  return slot.config_revision != packet.match_config_revision ||
         slot.advertised_game_mode != static_cast<GameModeType>(packet.match_game_mode) ||
         slot.advertised_active_node_count != packet.match_active_node_count;
}

}  // namespace

void DistributedState::begin(const uint8_t local_node_id, const MatchConfig& match_config,
                             const bool enabled, const bool transport_ready,
                             const uint32_t now_ms) {
  local_node_id_ = local_node_id;
  enabled_ = enabled;
  transport_ready_ = transport_ready;
  match_config_ = match_config;
  next_sequence_ = 0;
  last_remote_event_ = RemoteEvent{};
  initializeRemoteTable();
  setMatchConfig(match_config_);
  refreshSummary();
  reviewTimeouts(now_ms);
}

bool DistributedState::setMatchConfig(const MatchConfig& match_config) {
  match_config_ = match_config;
  progress_received_ = false;

  for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
    RemoteNodeStatus& slot = remote_statuses_[i];
    slot.active_in_match = isNodeActiveInMatch(match_config_, slot.node_id);
    slot.enabled_for_mode = isNodeEnabledForMode(match_config_, slot.node_id);
  }

  refreshSummary();
  return true;
}

void DistributedState::setTransportHealth(const bool transport_ready) {
  transport_ready_ = transport_ready;
  refreshSummary();
}

bool DistributedState::applyPacket(const StatePacket& packet, const uint32_t now_ms) {
  if (!enabled_ || !config::flags::kEnableDistributedState) {
    return false;
  }

  if (!isKnownMessageType(packet.message_type) || packet.node_id == local_node_id_ ||
      packet.node_id == constants::kInvalidNodeId ||
      packet.node_id > config::node::current().distributed.max_known_nodes) {
    return false;
  }

  RemoteNodeStatus* slot = remoteSlot(packet.node_id);
  if (slot == nullptr) {
    return false;
  }

  const MessageType message_type = static_cast<MessageType>(packet.message_type);
  if (message_type == MessageType::MODE_PROGRESS) return applyMatchProgress(packet, now_ms);
  const bool state_bearing = isStateBearingMessage(message_type);
  if (state_bearing && !shouldAcceptStateUpdate(packet, *slot)) {
    return false;
  }

  const NodeConnectivityState previous_health = slot->health;
  const ControlState previous_state = slot->state;
  const Team previous_owner = slot->owner;
  const uint32_t previous_logical_tick = slot->logical_tick;
  const bool config_changed = packetCarriesDifferentConfig(*slot, packet);

  slot->node_id = packet.node_id;
  slot->role = static_cast<NodeRole>(packet.node_role);
  slot->health = NodeConnectivityState::Fresh;
  slot->online = true;
  slot->ever_seen = true;
  slot->degraded_mode = protocolFlagSet(packet.flags, kFlagDegradedMode);
  slot->self_test_active = protocolFlagSet(packet.flags, kFlagSelfTestActive);
  slot->active_in_match = isNodeActiveInMatch(match_config_, packet.node_id);
  slot->enabled_for_mode = isNodeEnabledForMode(match_config_, packet.node_id);
  slot->last_seen_ms = now_ms;
  slot->last_uptime_ms = packet.uptime_ms;
  slot->last_sequence = packet.sequence;
  slot->last_message_type = packet.message_type;
  slot->flags = packet.flags;
  slot->advertised_game_mode = static_cast<GameModeType>(packet.match_game_mode);
  slot->advertised_active_node_count = packet.match_active_node_count;
  slot->config_revision = packet.match_config_revision;
  slot->match_flags = packet.match_flags;

  if (state_bearing) {
    slot->owner = static_cast<Team>(packet.owner_state);
    slot->state = static_cast<ControlState>(packet.control_state);
    slot->active_team = static_cast<Team>(packet.active_team);
    slot->capture_progress_percent = packet.capture_progress;
    slot->token_count = packet.token_count;
    slot->logical_tick = packet.logical_tick;
  }

  RemoteEventType event_type = classifyPacketEvent(message_type, previous_health, previous_state,
                                                   previous_owner, previous_logical_tick);
  if (config_changed && message_type == MessageType::MATCH_CONFIG_ANNOUNCE) {
    event_type = RemoteEventType::MatchConfigReceived;
  }
  if ((previous_health == NodeConnectivityState::Stale ||
       previous_health == NodeConnectivityState::Offline) &&
      slot->health == NodeConnectivityState::Fresh) {
    event_type = RemoteEventType::CommRecovered;
  }

  publishRemoteEvent(event_type, packet.node_id, packet.message_type, previous_health, slot->health,
                     now_ms, packet.logical_tick);
  refreshSummary();
  return event_type != RemoteEventType::None;
}

bool DistributedState::applyMatchProgress(const StatePacket& packet, const uint32_t now_ms) {
  MatchProgress decoded{};
  if (!readModeProgress(packet, match_config_, decoded)) return false;
  if (matchProgress(now_ms) != nullptr) {
    const uint32_t elapsed = packet.uptime_ms - progress_uptime_ms_;
    const uint16_t advance = static_cast<uint16_t>(packet.sequence - progress_sequence_);
    if (elapsed >= 0x80000000UL || advance == 0U || advance >= 0x8000U) return false;
  }
  match_progress_ = decoded;
  progress_seen_ms_ = now_ms;
  progress_uptime_ms_ = packet.uptime_ms;
  progress_sequence_ = packet.sequence;
  progress_received_ = true;
  return true;
}

const MatchProgress* DistributedState::matchProgress(const uint32_t now_ms) const {
  return transport_ready_ && progress_received_ &&
         now_ms - progress_seen_ms_ <= config::node::current().distributed.remote_stale_threshold_ms
      ? &match_progress_ : nullptr;
}

bool DistributedState::reviewTimeouts(const uint32_t now_ms) {
  if (!enabled_ || !config::flags::kEnableDistributedState) {
    return false;
  }

  bool changed = false;

  for (uint8_t i = 0; i < config::node::current().distributed.max_known_nodes; ++i) {
    RemoteNodeStatus& slot = remote_statuses_[i];
    if (slot.node_id == local_node_id_ || !slot.ever_seen) {
      slot.health = NodeConnectivityState::Unknown;
      slot.online = false;
      continue;
    }

    const NodeConnectivityState previous_health = slot.health;
    const uint32_t elapsed_ms = now_ms - slot.last_seen_ms;

    if (elapsed_ms > config::node::current().distributed.remote_timeout_ms) {
      slot.health = NodeConnectivityState::Offline;
      slot.online = false;
    } else if (elapsed_ms > config::node::current().distributed.remote_stale_threshold_ms) {
      slot.health = NodeConnectivityState::Stale;
      slot.online = true;
    } else {
      slot.health = NodeConnectivityState::Fresh;
      slot.online = true;
    }

    if (slot.health != previous_health) {
      changed = true;
      if (slot.health == NodeConnectivityState::Stale) {
        publishRemoteEvent(RemoteEventType::NodeStale, slot.node_id, slot.last_message_type,
                           previous_health, slot.health, now_ms, elapsed_ms);
      } else if (slot.health == NodeConnectivityState::Offline) {
        publishRemoteEvent(RemoteEventType::NodeOffline, slot.node_id, slot.last_message_type,
                           previous_health, slot.health, now_ms, elapsed_ms);
      }
    }
  }

  refreshSummary();
  return changed;
}

MessageType DistributedState::immediateMessageType(const LocalNodeStatus& local_status,
                                                   const SystemEvent& local_event) const {
  if (local_status.self_test_active) {
    return MessageType::SELF_TEST_PING;
  }

  if (local_status.degraded_mode || local_status.state == ControlState::ERROR_OR_DEGRADED_MODE) {
    return MessageType::ERROR_STATUS;
  }

  switch (local_event.type) {
    case SystemEventType::ButtonPressed:
      return isProgressState(local_status.state) ? MessageType::CAPTURE_STARTED
                                                 : MessageType::STATE_CHANGED;
    case SystemEventType::CaptureCompleted:
      return MessageType::CAPTURE_COMPLETED;
    case SystemEventType::NeutralizationCompleted:
      return MessageType::NEUTRALIZED;
    case SystemEventType::ButtonReleased:
    case SystemEventType::HoldThresholdReached:
    case SystemEventType::SelfTestModeRequested:
      return MessageType::STATE_CHANGED;
    case SystemEventType::None:
    default:
      return MessageType::STATE_SNAPSHOT;
  }
}

MessageType DistributedState::periodicMessageType(const LocalNodeStatus& local_status) const {
  if (local_status.self_test_active) {
    return MessageType::SELF_TEST_PING;
  }

  if (local_status.degraded_mode || local_status.state == ControlState::ERROR_OR_DEGRADED_MODE) {
    return MessageType::ERROR_STATUS;
  }

  return isProgressState(local_status.state) ? MessageType::CAPTURE_PROGRESS
                                             : MessageType::HEARTBEAT;
}

StatePacket DistributedState::makePacket(const LocalNodeStatus& local_status,
                                         const MatchConfig& match_config,
                                         const MessageType message_type,
                                         const uint32_t now_ms) {
  ++next_sequence_;
  return makeStatePacket(local_status, message_type, next_sequence_, now_ms, &match_config);
}

const RemoteNodeStatus* DistributedState::remoteStatuses() const {
  return remote_statuses_;
}

size_t DistributedState::remoteStatusCount() const {
  return constants::kMaxNetworkNodes;
}

const NetworkHealthSummary& DistributedState::networkSummary() const {
  return summary_;
}

const RemoteEvent& DistributedState::lastRemoteEvent() const {
  return last_remote_event_;
}

void DistributedState::initializeRemoteTable() {
  for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
    remote_statuses_[i] = RemoteNodeStatus{};
    remote_statuses_[i].node_id = static_cast<uint8_t>(i + 1U);
    remote_statuses_[i].role = (remote_statuses_[i].node_id == config::node::kOrganizerNodeId)
                                   ? NodeRole::Organizer
                                   : NodeRole::Point;
    remote_statuses_[i].active_in_match = isNodeActiveInMatch(match_config_, remote_statuses_[i].node_id);
    remote_statuses_[i].enabled_for_mode =
        isNodeEnabledForMode(match_config_, remote_statuses_[i].node_id);
  }
}

void DistributedState::refreshSummary() {
  summary_ = NetworkHealthSummary{};
  summary_.configured_nodes = static_cast<uint8_t>(
      match_config_.active_node_count > 0U &&
              isNodeActiveInMatch(match_config_, local_node_id_)
          ? match_config_.active_node_count - 1U
          : match_config_.active_node_count);
  summary_.local_transport_ready = transport_ready_;
  summary_.distributed_enabled = enabled_ && config::flags::kEnableDistributedState;

  if (!summary_.distributed_enabled) {
    summary_.degraded = false;
    return;
  }

  for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
    const RemoteNodeStatus& slot = remote_statuses_[i];
    if (slot.node_id == local_node_id_ || !slot.active_in_match) {
      continue;
    }

    switch (slot.health) {
      case NodeConnectivityState::Fresh:
        ++summary_.fresh_nodes;
        ++summary_.known_nodes;
        break;
      case NodeConnectivityState::Stale:
        ++summary_.stale_nodes;
        ++summary_.known_nodes;
        break;
      case NodeConnectivityState::Offline:
        ++summary_.offline_nodes;
        ++summary_.known_nodes;
        break;
      case NodeConnectivityState::Unknown:
      default:
        ++summary_.unknown_nodes;
        break;
    }
  }

  summary_.degraded = !summary_.local_transport_ready || summary_.stale_nodes > 0 ||
                      summary_.offline_nodes > 0;
}

RemoteNodeStatus* DistributedState::remoteSlot(const uint8_t node_id) {
  if (node_id == constants::kInvalidNodeId || node_id > constants::kMaxNetworkNodes) {
    return nullptr;
  }

  return &remote_statuses_[remoteIndexFromNodeId(node_id)];
}

bool DistributedState::shouldAcceptStateUpdate(const StatePacket& packet,
                                               const RemoteNodeStatus& slot) const {
  if (!slot.ever_seen || slot.health == NodeConnectivityState::Offline) {
    return true;
  }

  if (packet.logical_tick > slot.logical_tick) {
    return true;
  }

  if (packet.logical_tick < slot.logical_tick) {
    return false;
  }

  const uint16_t advance = static_cast<uint16_t>(packet.sequence - slot.last_sequence);
  return advance != 0U && advance < 0x8000U;
}

RemoteEventType DistributedState::classifyPacketEvent(const MessageType message_type,
                                                      const NodeConnectivityState previous_health,
                                                      const ControlState previous_state,
                                                      const Team previous_owner,
                                                      const uint32_t previous_logical_tick) const {
  switch (message_type) {
    case MessageType::ERROR_STATUS:
      return RemoteEventType::ErrorStatusReceived;

    case MessageType::MATCH_CONFIG_ANNOUNCE:
      return RemoteEventType::MatchConfigReceived;

    case MessageType::STATE_CHANGED:
    case MessageType::CAPTURE_STARTED:
    case MessageType::CAPTURE_PROGRESS:
    case MessageType::CAPTURE_COMPLETED:
    case MessageType::NEUTRALIZED:
      return RemoteEventType::StateChanged;

    case MessageType::STATE_SNAPSHOT:
    case MessageType::HELLO:
    case MessageType::SELF_TEST_PING:
      return RemoteEventType::SnapshotReceived;

    case MessageType::HEARTBEAT:
      return RemoteEventType::HeartbeatReceived;

    case MessageType::PING:
    case MessageType::PONG:
    case MessageType::ADMIN_COMMAND:
    case MessageType::MATCH_CONFIG_REQUEST:
      return RemoteEventType::None;

    case MessageType::SUPERIORITY_STARTED:
      return RemoteEventType::SuperiorityStartedReceived;

    case MessageType::SUPERIORITY_LOST:
      return RemoteEventType::SuperiorityLostReceived;

    case MessageType::OBJECTIVE_WARNING:
      return RemoteEventType::ObjectiveWarningReceived;

    case MessageType::OBJECTIVE_DISABLED:
      return RemoteEventType::ObjectiveDisabledReceived;

    case MessageType::MATCH_WON:
      return RemoteEventType::MatchWonReceived;
  }

  if (previous_health == NodeConnectivityState::Unknown) {
    return RemoteEventType::SnapshotReceived;
  }

  if (previous_state != ControlState::NEUTRAL_IDLE || previous_owner != Team::None ||
      previous_logical_tick != 0U) {
    return RemoteEventType::StateChanged;
  }

  return RemoteEventType::None;
}

void DistributedState::publishRemoteEvent(const RemoteEventType type, const uint8_t source_node_id,
                                          const uint8_t message_type,
                                          const NodeConnectivityState previous_health,
                                          const NodeConnectivityState current_health,
                                          const uint32_t now_ms, const uint32_t value) {
  last_remote_event_.type = type;
  last_remote_event_.source_node_id = source_node_id;
  last_remote_event_.message_type = message_type;
  last_remote_event_.previous_health = previous_health;
  last_remote_event_.current_health = current_health;
  last_remote_event_.timestamp_ms = now_ms;
  last_remote_event_.value = value;
}

}  // namespace iop
