#include "core/game_mode_engine.h"

#include "config/feature_flags.h"

namespace iop {

namespace {

constexpr uint8_t normalizedSmallMapThreshold(const MatchConfig& match_config) {
  return (match_config.small_map_threshold == 0U) ? 3U : match_config.small_map_threshold;
}

constexpr uint32_t normalizedDisableWarningMs(const MatchConfig& match_config) {
  if (match_config.superiority_hold_ms == 0U) {
    return 0U;
  }

  return (match_config.disable_warning_ms > match_config.superiority_hold_ms)
             ? match_config.superiority_hold_ms
             : match_config.disable_warning_ms;
}

constexpr Team opposingTeam(const Team team) {
  switch (team) {
    case Team::Blue:
      return Team::Red;
    case Team::Red:
      return Team::Blue;
    case Team::None:
    default:
      return Team::None;
  }
}

GlobalSuperiorityState superiorityStateFromOwner(const Team superiority_owner,
                                                 const MatchStateQuality global_quality,
                                                 const uint8_t blue_owned_nodes,
                                                 const uint8_t red_owned_nodes) {
  if (global_quality == MatchStateQuality::Degraded ||
      global_quality == MatchStateQuality::Partial) {
    return GlobalSuperiorityState::Degraded;
  }

  if (superiority_owner == Team::Blue) {
    return GlobalSuperiorityState::Blue;
  }
  if (superiority_owner == Team::Red) {
    return GlobalSuperiorityState::Red;
  }
  if (blue_owned_nodes == red_owned_nodes && blue_owned_nodes > 0U) {
    return GlobalSuperiorityState::Contested;
  }
  return GlobalSuperiorityState::None;
}

}  // namespace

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
  global_state_.local_node_active = isNodeActiveInMatch(match_config, local_node_id_);
  global_state_.local_node_capturable = isNodeEnabledForMode(match_config, local_node_id_);

  for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
    objective_availability_by_node_[i] = ObjectiveAvailability::Active;
  }

  if (gameModeUsesTicketDrain(match_config.game_mode)) {
    global_state_.blue_tickets_remaining = match_config.current_blue_tickets;
    global_state_.red_tickets_remaining = match_config.current_red_tickets;
  }

  resetEscalationTracking(now_ms);
  last_drain_tick_ms_ = now_ms;
  last_drain_source_ = GlobalSuperiorityState::None;
}

bool GameModeEngine::matchConfigChanged(const MatchConfig& match_config) const {
  if (current_config_.game_mode != match_config.game_mode ||
      current_config_.active_node_count != match_config.active_node_count ||
      current_config_.config_revision != match_config.config_revision ||
      current_config_.local_node_id != match_config.local_node_id ||
      current_config_.small_map_threshold != match_config.small_map_threshold ||
      current_config_.superiority_hold_ms != match_config.superiority_hold_ms ||
      current_config_.disable_warning_ms != match_config.disable_warning_ms) {
    return true;
  }

  for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
    if (current_config_.active_node_ids[i] != match_config.active_node_ids[i]) {
      return true;
    }
  }

  return false;
}

void GameModeEngine::resetEscalationTracking(const uint32_t now_ms) {
  escalation_superiority_owner_ = Team::None;
  escalation_hold_elapsed_ms_ = 0;
  last_escalation_tick_ms_ = now_ms;
}

void GameModeEngine::copyObjectiveAvailability(GlobalMatchState& next_state) const {
  for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
    next_state.objective_availability[i] = objective_availability_by_node_[i];
  }
}

MatchStateQuality GameModeEngine::evaluateGlobalQuality(
    const MatchConfig& match_config, const NodeConnectivityState* /*observed_connectivity*/,
    GlobalMatchState& next_state) const {
  if (match_config.game_mode == GameModeType::ESCALATION) {
    if (next_state.effective_active_node_count == 0U) {
      return MatchStateQuality::Unknown;
    }
    if (next_state.known_active_nodes < next_state.effective_active_node_count) {
      return MatchStateQuality::Degraded;
    }
    if (next_state.online_active_nodes < next_state.effective_active_node_count) {
      return MatchStateQuality::Partial;
    }
    return MatchStateQuality::Complete;
  }

  if (match_config.active_node_count == 0U) {
    return MatchStateQuality::Unknown;
  }
  if (next_state.known_active_nodes < match_config.active_node_count) {
    return MatchStateQuality::Degraded;
  }
  if (next_state.online_active_nodes < match_config.active_node_count) {
    return MatchStateQuality::Partial;
  }
  return MatchStateQuality::Complete;
}

Team GameModeEngine::evaluateSuperiorityOwner(const GlobalMatchState& next_state) const {
  if (next_state.blue_owned_nodes > next_state.red_owned_nodes) {
    return Team::Blue;
  }
  if (next_state.red_owned_nodes > next_state.blue_owned_nodes) {
    return Team::Red;
  }
  return Team::None;
}

uint8_t GameModeEngine::selectEscalationDisableTarget(const MatchConfig& match_config,
                                                      const Team superiority_owner,
                                                      const Team* observed_owners) const {
  const Team rival_team = opposingTeam(superiority_owner);
  if (rival_team == Team::None) {
    return constants::kInvalidNodeId;
  }

  for (uint8_t i = 0; i < match_config.active_node_count; ++i) {
    const uint8_t node_id = match_config.active_node_ids[i];
    const uint8_t node_index = remoteIndexFromNodeId(node_id);
    if (objective_availability_by_node_[node_index] == ObjectiveAvailability::Disabled ||
        observed_owners[node_index] != rival_team) {
      continue;
    }

    return node_id;
  }

  return constants::kInvalidNodeId;
}

void GameModeEngine::refreshEscalationCounts(const MatchConfig& match_config,
                                             const Team* observed_owners,
                                             const NodeConnectivityState* observed_connectivity,
                                             GlobalMatchState& next_state) const {
  next_state.known_active_nodes = 0;
  next_state.online_active_nodes = 0;
  next_state.blue_owned_nodes = 0;
  next_state.red_owned_nodes = 0;
  next_state.neutral_nodes = 0;
  next_state.effective_active_node_count = 0;
  next_state.disabled_nodes = 0;

  for (uint8_t i = 0; i < match_config.active_node_count; ++i) {
    const uint8_t node_id = match_config.active_node_ids[i];
    const uint8_t node_index = remoteIndexFromNodeId(node_id);
    if (objective_availability_by_node_[node_index] == ObjectiveAvailability::Disabled) {
      ++next_state.disabled_nodes;
      continue;
    }

    ++next_state.effective_active_node_count;

    if (observed_connectivity[node_index] == NodeConnectivityState::Fresh) {
      ++next_state.known_active_nodes;
      ++next_state.online_active_nodes;
    } else if (observed_connectivity[node_index] == NodeConnectivityState::Stale) {
      ++next_state.known_active_nodes;
    }

    if (observed_owners[node_index] == Team::Blue) {
      ++next_state.blue_owned_nodes;
    } else if (observed_owners[node_index] == Team::Red) {
      ++next_state.red_owned_nodes;
    } else {
      ++next_state.neutral_nodes;
    }
  }
}

void GameModeEngine::applyEscalationMode(const MatchConfig& match_config, const Team* observed_owners,
                                         const NodeConnectivityState* observed_connectivity,
                                         GlobalMatchState& next_state, const uint32_t now_ms) {
  copyObjectiveAvailability(next_state);
  refreshEscalationCounts(match_config, observed_owners, observed_connectivity, next_state);
  next_state.global_quality = evaluateGlobalQuality(match_config, observed_connectivity, next_state);
  next_state.degraded = (next_state.global_quality != MatchStateQuality::Complete);

  const uint8_t small_map_threshold = normalizedSmallMapThreshold(match_config);
  const bool large_map = match_config.active_node_count > small_map_threshold;

  if (global_state_.winner != Team::None) {
    next_state.superiority = superiorityStateFromOwner(
        evaluateSuperiorityOwner(next_state), next_state.global_quality, next_state.blue_owned_nodes,
        next_state.red_owned_nodes);
    next_state.superiority_owner = Team::None;
    next_state.superiority_hold_elapsed_ms = 0;
    next_state.pending_disable_target_node_id = constants::kInvalidNodeId;
    next_state.winner = global_state_.winner;
    return;
  }

  if (!large_map) {
    resetEscalationTracking(now_ms);
    next_state.superiority = superiorityStateFromOwner(
        evaluateSuperiorityOwner(next_state), next_state.global_quality, next_state.blue_owned_nodes,
        next_state.red_owned_nodes);
    next_state.superiority_owner = Team::None;
    next_state.superiority_hold_elapsed_ms = 0;
    next_state.pending_disable_target_node_id = constants::kInvalidNodeId;

    if (next_state.global_quality == MatchStateQuality::Complete &&
        next_state.effective_active_node_count > 0U) {
      const uint8_t majority = majorityThresholdForCount(next_state.effective_active_node_count);
      if (next_state.blue_owned_nodes >= majority) {
        next_state.winner = Team::Blue;
      } else if (next_state.red_owned_nodes >= majority) {
        next_state.winner = Team::Red;
      }
    }
    return;
  }

  const Team current_superiority_owner =
      (next_state.global_quality == MatchStateQuality::Complete) ? evaluateSuperiorityOwner(next_state)
                                                                 : Team::None;

  if (next_state.global_quality != MatchStateQuality::Complete) {
    last_escalation_tick_ms_ = now_ms;
    next_state.superiority = superiorityStateFromOwner(Team::None, next_state.global_quality,
                                                       next_state.blue_owned_nodes,
                                                       next_state.red_owned_nodes);
    next_state.superiority_owner = escalation_superiority_owner_;
    next_state.superiority_hold_elapsed_ms = escalation_hold_elapsed_ms_;
    next_state.pending_disable_target_node_id = constants::kInvalidNodeId;
    return;
  }

  next_state.superiority =
      superiorityStateFromOwner(current_superiority_owner, next_state.global_quality,
                                next_state.blue_owned_nodes, next_state.red_owned_nodes);

  if (current_superiority_owner == Team::None) {
    resetEscalationTracking(now_ms);
    next_state.superiority_owner = Team::None;
    next_state.superiority_hold_elapsed_ms = 0;
    next_state.pending_disable_target_node_id = constants::kInvalidNodeId;
    return;
  }

  uint8_t pending_disable_target =
      selectEscalationDisableTarget(match_config, current_superiority_owner, observed_owners);
  if (pending_disable_target == constants::kInvalidNodeId) {
    escalation_superiority_owner_ = current_superiority_owner;
    escalation_hold_elapsed_ms_ = 0;
    last_escalation_tick_ms_ = now_ms;
    next_state.superiority_owner = current_superiority_owner;
    next_state.superiority_hold_elapsed_ms = 0;
    next_state.pending_disable_target_node_id = constants::kInvalidNodeId;
  } else {
    if (escalation_superiority_owner_ != current_superiority_owner) {
      escalation_superiority_owner_ = current_superiority_owner;
      escalation_hold_elapsed_ms_ = 0;
      last_escalation_tick_ms_ = now_ms;
    } else if (global_state_.global_quality != MatchStateQuality::Complete) {
      last_escalation_tick_ms_ = now_ms;
    } else {
      escalation_hold_elapsed_ms_ += (now_ms - last_escalation_tick_ms_);
      last_escalation_tick_ms_ = now_ms;
    }

    next_state.superiority_owner = escalation_superiority_owner_;
    next_state.superiority_hold_elapsed_ms = escalation_hold_elapsed_ms_;
    next_state.pending_disable_target_node_id = pending_disable_target;

    if (match_config.superiority_hold_ms > 0U &&
        escalation_hold_elapsed_ms_ >= match_config.superiority_hold_ms) {
      objective_availability_by_node_[remoteIndexFromNodeId(pending_disable_target)] =
          ObjectiveAvailability::Disabled;
      escalation_hold_elapsed_ms_ = 0;
      last_escalation_tick_ms_ = now_ms;

      copyObjectiveAvailability(next_state);
      refreshEscalationCounts(match_config, observed_owners, observed_connectivity, next_state);
      next_state.global_quality =
          evaluateGlobalQuality(match_config, observed_connectivity, next_state);
      next_state.degraded = (next_state.global_quality != MatchStateQuality::Complete);

      const Team post_disable_superiority_owner =
          (next_state.global_quality == MatchStateQuality::Complete)
              ? evaluateSuperiorityOwner(next_state)
              : Team::None;
      next_state.superiority = superiorityStateFromOwner(
          post_disable_superiority_owner, next_state.global_quality, next_state.blue_owned_nodes,
          next_state.red_owned_nodes);
      next_state.superiority_owner = post_disable_superiority_owner;
      next_state.superiority_hold_elapsed_ms = 0;

      if (post_disable_superiority_owner != Team::None) {
        escalation_superiority_owner_ = post_disable_superiority_owner;
      }

      next_state.pending_disable_target_node_id =
          (next_state.global_quality == MatchStateQuality::Complete)
              ? selectEscalationDisableTarget(match_config, post_disable_superiority_owner,
                                             observed_owners)
              : constants::kInvalidNodeId;
    } else {
      copyObjectiveAvailability(next_state);
      const uint32_t warning_ms = normalizedDisableWarningMs(match_config);
      if (warning_ms > 0U &&
          (match_config.superiority_hold_ms - escalation_hold_elapsed_ms_) <= warning_ms) {
        next_state.objective_availability[remoteIndexFromNodeId(pending_disable_target)] =
            ObjectiveAvailability::WarningDisable;
      }
    }
  }

  if (next_state.global_quality == MatchStateQuality::Complete &&
      next_state.effective_active_node_count > 0U) {
    if (next_state.blue_owned_nodes == next_state.effective_active_node_count) {
      next_state.winner = Team::Blue;
    } else if (next_state.red_owned_nodes == next_state.effective_active_node_count) {
      next_state.winner = Team::Red;
    } else if (next_state.effective_active_node_count <= small_map_threshold) {
      const uint8_t majority = majorityThresholdForCount(next_state.effective_active_node_count);
      if (next_state.blue_owned_nodes >= majority) {
        next_state.winner = Team::Blue;
      } else if (next_state.red_owned_nodes >= majority) {
        next_state.winner = Team::Red;
      }
    }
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
  next_state.active_node_count = match_config.active_node_count;
  next_state.blue_tickets_remaining =
      gameModeUsesTicketDrain(match_config.game_mode) ? global_state_.blue_tickets_remaining : 0U;
  next_state.red_tickets_remaining =
      gameModeUsesTicketDrain(match_config.game_mode) ? global_state_.red_tickets_remaining : 0U;
  next_state.local_node_active = isNodeActiveInMatch(match_config, local_status.node_id);
  next_state.local_node_capturable = isNodeCapturable(local_status.node_id, match_config, local_status,
                                                      remote_statuses, remote_count);
  next_state.organizer_present = (local_status.role == NodeRole::Organizer);
  next_state.pending_disable_target_node_id = constants::kInvalidNodeId;
  copyObjectiveAvailability(next_state);

  Team observed_owners[constants::kMaxNetworkNodes]{};
  NodeConnectivityState observed_connectivity[constants::kMaxNetworkNodes]{};

  for (uint8_t i = 0; i < match_config.active_node_count; ++i) {
    const uint8_t node_id = match_config.active_node_ids[i];
    NodeConnectivityState connectivity = NodeConnectivityState::Unknown;
    observed_owners[remoteIndexFromNodeId(node_id)] =
        ownerForNode(node_id, match_config, local_status, remote_statuses, remote_count, connectivity);
    observed_connectivity[remoteIndexFromNodeId(node_id)] = connectivity;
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

  if (match_config.game_mode == GameModeType::DATA_DOWNLOAD) {
    // Los destinos del maletin son ubicaciones locales, no objetivos territoriales de la red.
    next_state.global_quality = MatchStateQuality::Complete;
    next_state.degraded = false;
    next_state.local_node_capturable = false;
  } else if (match_config.game_mode == GameModeType::ESCALATION) {
    applyEscalationMode(match_config, observed_owners, observed_connectivity, next_state, now_ms);
  } else {
    next_state.known_active_nodes = 0;
    next_state.online_active_nodes = 0;
    next_state.blue_owned_nodes = 0;
    next_state.red_owned_nodes = 0;
    next_state.neutral_nodes = 0;
    next_state.effective_active_node_count = match_config.active_node_count;

    for (uint8_t i = 0; i < match_config.active_node_count; ++i) {
      const uint8_t node_id = match_config.active_node_ids[i];
      const uint8_t node_index = remoteIndexFromNodeId(node_id);
      if (observed_connectivity[node_index] == NodeConnectivityState::Fresh) {
        ++next_state.known_active_nodes;
        ++next_state.online_active_nodes;
      } else if (observed_connectivity[node_index] == NodeConnectivityState::Stale) {
        ++next_state.known_active_nodes;
      }

      if (observed_owners[node_index] == Team::Blue) {
        ++next_state.blue_owned_nodes;
      } else if (observed_owners[node_index] == Team::Red) {
        ++next_state.red_owned_nodes;
      } else {
        ++next_state.neutral_nodes;
      }
    }

    next_state.global_quality = evaluateGlobalQuality(match_config, observed_connectivity, next_state);
    next_state.degraded = (next_state.global_quality != MatchStateQuality::Complete);

    switch (match_config.game_mode) {
      case GameModeType::CONQUEST_SUPERIORITY:
        if (!config::flags::kEnableConquestSuperiorityMode ||
            next_state.global_quality != MatchStateQuality::Complete) {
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

      case GameModeType::KING_OF_THE_HILL: {
        if (next_state.global_quality != MatchStateQuality::Complete) {
          next_state.superiority = GlobalSuperiorityState::Degraded;
        } else {
          const uint8_t hill_id = match_config.active_node_ids[0];
          const Team hill_owner = observed_owners[remoteIndexFromNodeId(hill_id)];
          if (hill_owner == Team::Blue) {
            next_state.superiority = GlobalSuperiorityState::Blue;
          } else if (hill_owner == Team::Red) {
            next_state.superiority = GlobalSuperiorityState::Red;
          } else {
            next_state.superiority = GlobalSuperiorityState::None;
          }
        }
        break;
      }

      case GameModeType::RUSH_OR_SECTOR:
        next_state.superiority =
            next_state.global_quality == MatchStateQuality::Complete ? GlobalSuperiorityState::None
                                                                     : GlobalSuperiorityState::Degraded;
        break;

      case GameModeType::ESCALATION:
      case GameModeType::Unknown:
      default:
        next_state.global_quality = MatchStateQuality::Unknown;
        next_state.superiority = GlobalSuperiorityState::None;
        break;
    }

    applyTicketDrain(match_config, next_state, now_ms);

    if (next_state.blue_tickets_remaining == 0U && next_state.red_tickets_remaining > 0U) {
      next_state.winner = Team::Red;
    } else if (next_state.red_tickets_remaining == 0U &&
               next_state.blue_tickets_remaining > 0U) {
      next_state.winner = Team::Blue;
    } else {
      next_state.winner = Team::None;
    }
  }

  next_state.local_node_capturable =
      isNodeCapturable(local_status.node_id, match_config, local_status, remote_statuses,
                       remote_count);

  bool changed =
      config_changed || next_state.game_mode != global_state_.game_mode ||
      next_state.global_quality != global_state_.global_quality ||
      next_state.superiority != global_state_.superiority ||
      next_state.superiority_owner != global_state_.superiority_owner ||
      next_state.superiority_hold_elapsed_ms != global_state_.superiority_hold_elapsed_ms ||
      next_state.pending_disable_target_node_id != global_state_.pending_disable_target_node_id ||
      next_state.winner != global_state_.winner ||
      next_state.effective_active_node_count != global_state_.effective_active_node_count ||
      next_state.blue_owned_nodes != global_state_.blue_owned_nodes ||
      next_state.red_owned_nodes != global_state_.red_owned_nodes ||
      next_state.neutral_nodes != global_state_.neutral_nodes ||
      next_state.disabled_nodes != global_state_.disabled_nodes ||
      next_state.blue_tickets_remaining != global_state_.blue_tickets_remaining ||
      next_state.red_tickets_remaining != global_state_.red_tickets_remaining ||
      next_state.degraded != global_state_.degraded ||
      next_state.config_mismatch_detected != global_state_.config_mismatch_detected ||
      next_state.local_node_capturable != global_state_.local_node_capturable;

  if (!changed) {
    for (uint8_t i = 0; i < constants::kMaxNetworkNodes; ++i) {
      if (next_state.objective_availability[i] != global_state_.objective_availability[i]) {
        changed = true;
        break;
      }
    }
  }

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

  if (match_config.game_mode == GameModeType::ESCALATION &&
      !objectiveAvailabilityAllowsCapture(
          objective_availability_by_node_[remoteIndexFromNodeId(node_id)])) {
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

bool GameModeEngine::applyTicketDrain(const MatchConfig& match_config, GlobalMatchState& next_state,
                                      const uint32_t now_ms) {
  if (match_config.game_mode != GameModeType::CONQUEST_SUPERIORITY ||
      next_state.global_quality != MatchStateQuality::Complete ||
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
