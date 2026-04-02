#include "core/game_mode_engine.h"

#include "config/feature_flags.h"

namespace iop {

void GameModeEngine::begin(const MatchConfig& match_config, const uint8_t local_node_id,
                           const uint32_t now_ms) {
  local_node_id_ = local_node_id;
  resetDerivedState(match_config, now_ms);
}

bool GameModeEngine::setMatchConfig(const MatchConfig& match_config, const uint32_t now_ms) {
  resetDerivedState(match_config, now_ms);
  return true;
}

void GameModeEngine::resetDerivedState(const MatchConfig& match_config, const uint32_t now_ms) {
  current_config_ = match_config;
  global_state_ = GlobalMatchState{};
  global_state_.game_mode = match_config.game_mode;
  global_state_.winning_score = (match_config.winning_score == 0U) ? 3U : match_config.winning_score;
  global_state_.local_node_active = isNodeActiveInMatch(match_config, local_node_id_);
  global_state_.local_node_capturable = isNodeEnabledForMode(match_config, local_node_id_);

  if (gameModeUsesTicketDrain(match_config.game_mode)) {
    global_state_.blue_tickets_remaining = match_config.current_blue_tickets;
    global_state_.red_tickets_remaining = match_config.current_red_tickets;
  }

  resetScoreTracking();
  last_drain_tick_ms_ = now_ms;
  last_drain_source_ = GlobalSuperiorityState::None;
}

bool GameModeEngine::matchConfigChanged(const MatchConfig& match_config) const {
  if (current_config_.game_mode != match_config.game_mode ||
      current_config_.active_node_count != match_config.active_node_count ||
      current_config_.config_revision != match_config.config_revision ||
      current_config_.local_node_id != match_config.local_node_id ||
      current_config_.winning_score != match_config.winning_score) {
    return true;
  }

  for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
    if (current_config_.active_node_ids[i] != match_config.active_node_ids[i]) {
      return true;
    }
  }

  return false;
}

void GameModeEngine::resetScoreTracking() {
  for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
    tracked_owner_by_node_[i] = Team::None;
    tracked_owner_valid_by_node_[i] = false;
  }
}

bool GameModeEngine::update(const MatchConfig& match_config, const LocalNodeStatus& local_status,
                            const RemoteNodeStatus* remote_statuses, const size_t remote_count,
                            const uint32_t now_ms) {
  const bool config_changed = matchConfigChanged(match_config);
  if (config_changed) {
    resetDerivedState(match_config, now_ms);
  }

  current_config_ = match_config;

  GlobalMatchState next_state{};
  next_state.game_mode = match_config.game_mode;
  next_state.winning_score = (match_config.winning_score == 0U) ? 3U : match_config.winning_score;
  next_state.active_node_count = match_config.active_node_count;
  next_state.blue_score = global_state_.blue_score;
  next_state.red_score = global_state_.red_score;
  next_state.blue_tickets_remaining =
      gameModeUsesTicketDrain(match_config.game_mode) ? global_state_.blue_tickets_remaining : 0U;
  next_state.red_tickets_remaining =
      gameModeUsesTicketDrain(match_config.game_mode) ? global_state_.red_tickets_remaining : 0U;
  next_state.local_node_active = isNodeActiveInMatch(match_config, local_status.node_id);
  next_state.local_node_capturable =
      isNodeCapturable(local_status.node_id, match_config, local_status, remote_statuses,
                       remote_count);
  next_state.organizer_present = (local_status.role == NodeRole::Organizer);

  Team observed_owners[constants::kMaxNetworkNodes]{};
  bool observed_owner_valid[constants::kMaxNetworkNodes]{};

  bool saw_stale = false;
  bool saw_missing = false;

  for (uint8_t i = 0; i < match_config.active_node_count; ++i) {
    const uint8_t node_id = match_config.active_node_ids[i];
    NodeConnectivityState connectivity = NodeConnectivityState::Unknown;
    const Team owner =
        ownerForNode(node_id, match_config, local_status, remote_statuses, remote_count, connectivity);
    const uint8_t node_index = remoteIndexFromNodeId(node_id);
    const bool owner_known =
        (node_id == local_status.node_id) || remoteNodeIsReachable(connectivity);
    observed_owners[node_index] = owner;
    observed_owner_valid[node_index] = owner_known;

    if (connectivity == NodeConnectivityState::Fresh) {
      ++next_state.known_active_nodes;
      ++next_state.online_active_nodes;
    } else if (connectivity == NodeConnectivityState::Stale) {
      ++next_state.known_active_nodes;
      saw_stale = true;
    } else {
      saw_missing = true;
    }

    if (owner == Team::Blue) {
      ++next_state.blue_owned_nodes;
    } else if (owner == Team::Red) {
      ++next_state.red_owned_nodes;
    } else {
      ++next_state.neutral_nodes;
    }
  }

  for (size_t i = 0; i < remote_count; ++i) {
    const RemoteNodeStatus& remote = remote_statuses[i];
    if (!remote.ever_seen || !remoteNodeIsReachable(remote.health)) {
      continue;
    }
    if (remote.role == NodeRole::Organizer) {
      next_state.organizer_present = true;
    }
    if (remote.advertised_game_mode != GameModeType::Unknown &&
        (remote.advertised_game_mode != match_config.game_mode ||
         remote.advertised_active_node_count != match_config.active_node_count ||
         remote.config_revision != match_config.config_revision)) {
      next_state.config_mismatch_detected = true;
    }
  }

  if (match_config.active_node_count == 0U) {
    next_state.quality = MatchStateQuality::Unknown;
  } else if (saw_missing) {
    next_state.quality = MatchStateQuality::Degraded;
  } else if (saw_stale) {
    next_state.quality = MatchStateQuality::Partial;
  } else {
    next_state.quality = MatchStateQuality::Complete;
  }

  next_state.degraded = (next_state.quality != MatchStateQuality::Complete);

  switch (match_config.game_mode) {
    case GameModeType::ESCALATION:
      next_state.superiority = GlobalSuperiorityState::None;
      next_state.blue_drain_per_interval = 0;
      next_state.red_drain_per_interval = 0;
      applyEscalationScore(match_config, observed_owners, observed_owner_valid, next_state);
      break;

    case GameModeType::CONQUEST_SUPERIORITY:
      if (!config::flags::kEnableConquestSuperiorityMode ||
          next_state.quality != MatchStateQuality::Complete) {
        next_state.superiority = next_state.degraded ? GlobalSuperiorityState::Degraded
                                                     : GlobalSuperiorityState::None;
      } else if (next_state.blue_owned_nodes >= majorityThreshold(match_config)) {
        next_state.superiority = GlobalSuperiorityState::Blue;
        next_state.red_drain_per_interval = match_config.superiority_drain_step;
      } else if (next_state.red_owned_nodes >= majorityThreshold(match_config)) {
        next_state.superiority = GlobalSuperiorityState::Red;
        next_state.blue_drain_per_interval = match_config.superiority_drain_step;
      } else if (next_state.blue_owned_nodes == next_state.red_owned_nodes &&
                 next_state.blue_owned_nodes > 0U) {
        next_state.superiority = GlobalSuperiorityState::Contested;
      } else {
        next_state.superiority = GlobalSuperiorityState::None;
      }
      break;

    case GameModeType::KING_OF_THE_HILL:
      if (next_state.quality != MatchStateQuality::Complete) {
        next_state.superiority = GlobalSuperiorityState::Degraded;
      } else {
        const uint8_t hill_id = match_config.active_node_ids[0];
        NodeConnectivityState hill_connectivity = NodeConnectivityState::Unknown;
        const Team hill_owner = ownerForNode(hill_id, match_config, local_status, remote_statuses,
                                             remote_count, hill_connectivity);
        if (hill_owner == Team::Blue) {
          next_state.superiority = GlobalSuperiorityState::Blue;
        } else if (hill_owner == Team::Red) {
          next_state.superiority = GlobalSuperiorityState::Red;
        } else {
          next_state.superiority = GlobalSuperiorityState::None;
        }
      }
      break;

    case GameModeType::RUSH_OR_SECTOR:
      next_state.superiority =
          next_state.quality == MatchStateQuality::Complete ? GlobalSuperiorityState::None
                                                            : GlobalSuperiorityState::Degraded;
      break;

    case GameModeType::Unknown:
    default:
      next_state.quality = MatchStateQuality::Unknown;
      next_state.superiority = GlobalSuperiorityState::None;
      break;
  }

  applyTicketDrain(match_config, next_state, now_ms);

  const bool score_victory_mode =
      gameModeUsesGlobalScore(match_config.game_mode) && next_state.winning_score > 0U;
  const bool blue_reached_score = score_victory_mode &&
                                  next_state.blue_score >= next_state.winning_score;
  const bool red_reached_score = score_victory_mode &&
                                 next_state.red_score >= next_state.winning_score;

  if (blue_reached_score && !red_reached_score) {
    next_state.winner = Team::Blue;
  } else if (red_reached_score && !blue_reached_score) {
    next_state.winner = Team::Red;
  } else if (next_state.blue_tickets_remaining == 0U && next_state.red_tickets_remaining > 0U) {
    next_state.winner = Team::Red;
  } else if (next_state.red_tickets_remaining == 0U && next_state.blue_tickets_remaining > 0U) {
    next_state.winner = Team::Blue;
  } else {
    next_state.winner = Team::None;
  }

  const bool changed =
      config_changed ||
      next_state.game_mode != global_state_.game_mode ||
      next_state.quality != global_state_.quality ||
      next_state.superiority != global_state_.superiority ||
      next_state.winner != global_state_.winner ||
      next_state.blue_score != global_state_.blue_score ||
      next_state.red_score != global_state_.red_score ||
      next_state.winning_score != global_state_.winning_score ||
      next_state.blue_owned_nodes != global_state_.blue_owned_nodes ||
      next_state.red_owned_nodes != global_state_.red_owned_nodes ||
      next_state.blue_tickets_remaining != global_state_.blue_tickets_remaining ||
      next_state.red_tickets_remaining != global_state_.red_tickets_remaining ||
      next_state.degraded != global_state_.degraded ||
      next_state.config_mismatch_detected != global_state_.config_mismatch_detected ||
      next_state.local_node_capturable != global_state_.local_node_capturable;

  global_state_ = next_state;
  return changed;
}

const GlobalMatchState& GameModeEngine::state() const {
  return global_state_;
}

const RemoteNodeStatus* GameModeEngine::remoteNodeById(const RemoteNodeStatus* remote_statuses,
                                                       const size_t remote_count,
                                                       const uint8_t node_id) const {
  for (size_t i = 0; i < remote_count; ++i) {
    if (remote_statuses[i].node_id == node_id) {
      return &remote_statuses[i];
    }
  }

  return nullptr;
}

Team GameModeEngine::ownerForNode(const uint8_t node_id, const MatchConfig& match_config,
                                  const LocalNodeStatus& local_status,
                                  const RemoteNodeStatus* remote_statuses,
                                  const size_t remote_count,
                                  NodeConnectivityState& connectivity) const {
  if (!isNodeActiveInMatch(match_config, node_id)) {
    connectivity = NodeConnectivityState::Unknown;
    return Team::None;
  }

  if (node_id == local_status.node_id) {
    connectivity = NodeConnectivityState::Fresh;
    return local_status.owner;
  }

  const RemoteNodeStatus* remote = remoteNodeById(remote_statuses, remote_count, node_id);
  if (remote == nullptr) {
    connectivity = NodeConnectivityState::Unknown;
    return Team::None;
  }

  connectivity = remote->health;
  return remoteNodeIsReachable(remote->health) ? remote->owner : Team::None;
}

bool GameModeEngine::isNodeCapturable(const uint8_t node_id, const MatchConfig& match_config,
                                      const LocalNodeStatus& local_status,
                                      const RemoteNodeStatus* remote_statuses,
                                      const size_t remote_count) const {
  const NodeDescriptor* descriptor = findNodeDescriptor(match_config.topology, node_id);
  if (descriptor == nullptr || !descriptor->enabled_for_mode) {
    return false;
  }

  if (match_config.game_mode != GameModeType::RUSH_OR_SECTOR ||
      descriptor->depends_on_node_id == constants::kInvalidNodeId) {
    return descriptor->capturable;
  }

  NodeConnectivityState dependency_connectivity = NodeConnectivityState::Unknown;
  const Team dependency_owner =
      ownerForNode(descriptor->depends_on_node_id, match_config, local_status, remote_statuses,
                   remote_count, dependency_connectivity);
  return dependency_connectivity == NodeConnectivityState::Fresh &&
         dependency_owner != Team::None;
}

void GameModeEngine::applyEscalationScore(const MatchConfig& match_config,
                                          const Team* observed_owners,
                                          const bool* observed_owner_valid,
                                          GlobalMatchState& next_state) {
  if (!gameModeUsesGlobalScore(match_config.game_mode)) {
    return;
  }

  for (uint8_t i = 0; i < match_config.active_node_count; ++i) {
    const uint8_t node_id = match_config.active_node_ids[i];
    const uint8_t node_index = remoteIndexFromNodeId(node_id);
    if (!observed_owner_valid[node_index]) {
      continue;
    }

    const Team observed_owner = observed_owners[node_index];
    if (!tracked_owner_valid_by_node_[node_index]) {
      tracked_owner_by_node_[node_index] = observed_owner;
      tracked_owner_valid_by_node_[node_index] = true;
      continue;
    }

    if (tracked_owner_by_node_[node_index] == observed_owner) {
      continue;
    }

    tracked_owner_by_node_[node_index] = observed_owner;
    if (global_state_.winner != Team::None || observed_owner == Team::None) {
      continue;
    }

    if (observed_owner == Team::Blue) {
      ++next_state.blue_score;
    } else if (observed_owner == Team::Red) {
      ++next_state.red_score;
    }
  }
}

bool GameModeEngine::applyTicketDrain(const MatchConfig& match_config, GlobalMatchState& next_state,
                                      const uint32_t now_ms) {
  if (match_config.game_mode != GameModeType::CONQUEST_SUPERIORITY ||
      next_state.quality != MatchStateQuality::Complete ||
      next_state.superiority == GlobalSuperiorityState::None ||
      next_state.superiority == GlobalSuperiorityState::Contested ||
      next_state.superiority == GlobalSuperiorityState::Degraded ||
      match_config.superiority_drain_interval_ms == 0U ||
      match_config.superiority_drain_step == 0U) {
    next_state.blue_drain_per_interval = 0;
    next_state.red_drain_per_interval = 0;
    last_drain_source_ = GlobalSuperiorityState::None;
    last_drain_tick_ms_ = now_ms;
    return false;
  }

  if (last_drain_source_ != next_state.superiority) {
    last_drain_source_ = next_state.superiority;
    last_drain_tick_ms_ = now_ms;
    return false;
  }

  bool changed = false;
  while ((now_ms - last_drain_tick_ms_) >= match_config.superiority_drain_interval_ms) {
    last_drain_tick_ms_ += match_config.superiority_drain_interval_ms;

    if (next_state.superiority == GlobalSuperiorityState::Blue &&
        next_state.red_tickets_remaining > 0U) {
      const uint16_t drain = next_state.red_tickets_remaining >= match_config.superiority_drain_step
                                 ? match_config.superiority_drain_step
                                 : next_state.red_tickets_remaining;
      next_state.red_tickets_remaining =
          static_cast<uint16_t>(next_state.red_tickets_remaining - drain);
      changed = true;
    } else if (next_state.superiority == GlobalSuperiorityState::Red &&
               next_state.blue_tickets_remaining > 0U) {
      const uint16_t drain = next_state.blue_tickets_remaining >= match_config.superiority_drain_step
                                 ? match_config.superiority_drain_step
                                 : next_state.blue_tickets_remaining;
      next_state.blue_tickets_remaining =
          static_cast<uint16_t>(next_state.blue_tickets_remaining - drain);
      changed = true;
    }
  }

  return changed;
}

}  // namespace iop
