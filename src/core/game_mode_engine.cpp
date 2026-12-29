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
  if (match_config.game_mode == GameModeType::RUSH_OR_SECTOR) {
    global_state_.progress.rush_remaining_ms = match_config.rush_duration_ms;
    global_state_.local_node_capturable = false;
  }
  last_progress_tick_ms_ = now_ms;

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
      current_config_.disable_warning_ms != match_config.disable_warning_ms ||
      current_config_.hill_hold_ms != match_config.hill_hold_ms ||
      current_config_.rush_duration_ms != match_config.rush_duration_ms) {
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

void GameModeEngine::applyTimedMode(const MatchConfig& match_config, const LocalNodeStatus& local_status,
                                    const Team* observed_owners, const MatchProgress* remote_progress,
                                    GlobalMatchState& next_state, const uint32_t now_ms) {
  const bool hill = match_config.game_mode == GameModeType::KING_OF_THE_HILL;
  const uint8_t authority = match_config.active_node_ids[0];
  const bool local_authority = local_status.node_id == authority;
  const Team hill_owner = hill ? observed_owners[remoteIndexFromNodeId(authority)] : Team::None;
  const uint32_t elapsed = now_ms - last_progress_tick_ms_;
  last_progress_tick_ms_ = now_ms;
  auto progress = global_state_.progress;

  if (!local_authority) {
    if (remote_progress) progress = *remote_progress;
    else progress.running = false;
  } else if (progress.winner == Team::None && hill) {
    if (progress.running) {
      const Team previous_owner = global_state_.superiority_owner;
      auto& score = previous_owner == Team::Blue ? progress.blue_hold_ms : progress.red_hold_ms;
      const uint32_t remaining = match_config.hill_hold_ms - score;
      score += elapsed < remaining ? elapsed : remaining;
      if (score == match_config.hill_hold_ms) progress.winner = previous_owner;
    }
    progress.running = progress.winner == Team::None && hill_owner != Team::None &&
                       !local_status.self_test_active;
  } else if (progress.winner == Team::None) {
    const bool ready = next_state.global_quality == MatchStateQuality::Complete &&
                       !local_status.self_test_active;
    if (progress.running && ready) {
      const uint32_t remaining = progress.rush_remaining_ms;
      progress.rush_remaining_ms = elapsed < remaining ? remaining - elapsed : 0U;
      if (progress.rush_remaining_ms == 0U) progress.winner = Team::Red;
    }
    if (ready && progress.winner == Team::None) {
      const uint8_t sector_id = match_config.active_node_ids[progress.rush_sectors_taken];
      if (observed_owners[remoteIndexFromNodeId(sector_id)] == Team::Blue &&
          ++progress.rush_sectors_taken == match_config.active_node_count) {
        progress.winner = Team::Blue;
      }
    }
    progress.running = ready && progress.winner == Team::None;
  }

  next_state.progress = progress;
  next_state.winner = progress.winner;
  if (hill) {
    next_state.superiority_owner = hill_owner;
    const bool hill_status_available = local_authority || remote_progress != nullptr;
    next_state.superiority = superiorityStateFromOwner(
        hill_owner, hill_status_available ? MatchStateQuality::Complete : MatchStateQuality::Degraded,
        0, 0);
    return;
  }

  next_state.superiority = next_state.degraded ? GlobalSuperiorityState::Degraded
                                              : GlobalSuperiorityState::None;
  for (uint8_t index = 0; index < progress.rush_sectors_taken; ++index) {
    next_state.objective_availability[remoteIndexFromNodeId(match_config.active_node_ids[index])] =
        ObjectiveAvailability::Disabled;
  }
  next_state.disabled_nodes = progress.rush_sectors_taken;
  next_state.local_node_capturable = progress.running && !next_state.degraded &&
      progress.rush_sectors_taken < match_config.active_node_count &&
      match_config.active_node_ids[progress.rush_sectors_taken] == local_status.node_id &&
      local_status.owner != Team::Blue;
}

bool GameModeEngine::update(const MatchConfig& match_config, const LocalNodeStatus& local_status,
                            const RemoteNodeStatus* remote_statuses, const size_t remote_count,
                            const uint32_t now_ms, const MatchProgress* remote_progress) {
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
  const auto* local_descriptor = findNodeDescriptor(match_config.topology, local_status.node_id);
  next_state.local_node_capturable = local_descriptor != nullptr && local_descriptor->capturable;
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

      case GameModeType::KING_OF_THE_HILL:
      case GameModeType::RUSH_OR_SECTOR:
        if (match_config.active_node_count != 0U) {
          applyTimedMode(match_config, local_status, observed_owners, remote_progress, next_state, now_ms);
        }
        break;

      case GameModeType::ESCALATION:
      case GameModeType::Unknown:
      default:
        next_state.global_quality = MatchStateQuality::Unknown;
        next_state.superiority = GlobalSuperiorityState::None;
        break;
    }

    if (gameModeUsesTicketDrain(match_config.game_mode)) {
      next_state.winner = global_state_.winner;
      if (next_state.winner == Team::None) {
        applyTicketDrain(match_config, next_state, now_ms);
        if (next_state.blue_tickets_remaining == 0U && next_state.red_tickets_remaining > 0U) {
          next_state.winner = Team::Red;
        } else if (next_state.red_tickets_remaining == 0U && next_state.blue_tickets_remaining > 0U) {
          next_state.winner = Team::Blue;
        }
      }
    }
  }

  next_state.local_node_capturable = next_state.local_node_capturable &&
      next_state.winner == Team::None &&
      objectiveAvailabilityAllowsCapture(objectiveAvailabilityForNode(next_state, local_status.node_id));

  bool changed =
      config_changed || next_state.game_mode != global_state_.game_mode ||
      next_state.global_quality != global_state_.global_quality ||
      next_state.superiority != global_state_.superiority ||
      next_state.superiority_owner != global_state_.superiority_owner ||
      next_state.superiority_hold_elapsed_ms != global_state_.superiority_hold_elapsed_ms ||
      next_state.pending_disable_target_node_id != global_state_.pending_disable_target_node_id ||
      next_state.winner != global_state_.winner ||
      next_state.progress != global_state_.progress ||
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

  if (gameModeUsesMatchProgress(match_config.game_mode) &&
      (remote->role != NodeRole::Point || remote->self_test_active || remote->degraded_mode ||
       remote->advertised_game_mode != match_config.game_mode ||
       remote->advertised_active_node_count != match_config.active_node_count ||
       remote->config_revision != match_config.config_revision)) {
    connectivity = NodeConnectivityState::Unknown;
    return Team::None;
  }
  connectivity = remote->health;
  return remoteNodeIsReachable(remote->health) ? remote->owner : Team::None;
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

  const uint32_t intervals = (now_ms - last_drain_tick_ms_) / match_config.superiority_drain_interval_ms;
  last_drain_tick_ms_ += intervals * match_config.superiority_drain_interval_ms;
  auto& tickets = next_state.superiority == GlobalSuperiorityState::Blue
                      ? next_state.red_tickets_remaining : next_state.blue_tickets_remaining;
  const uint64_t drain = static_cast<uint64_t>(intervals) * match_config.superiority_drain_step;
  const uint16_t previous = tickets;
  tickets = drain < tickets ? static_cast<uint16_t>(tickets - drain) : 0U;
  return tickets != previous;
}

}  // namespace iop
