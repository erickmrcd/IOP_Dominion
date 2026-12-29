#pragma once

#include <stddef.h>
#include <stdint.h>

#include "core/match_config.h"
#include "core/types.h"

namespace iop {

class GameModeEngine {
 public:
  void begin(const MatchConfig& match_config, uint8_t local_node_id, uint32_t now_ms);
  bool setMatchConfig(const MatchConfig& match_config, uint32_t now_ms);
  bool update(const MatchConfig& match_config, const LocalNodeStatus& local_status,
              const RemoteNodeStatus* remote_statuses, size_t remote_count, uint32_t now_ms,
              const MatchProgress* remote_progress = nullptr);

  const GlobalMatchState& state() const;
  void pauseTimedMatch(uint32_t now_ms) { last_progress_tick_ms_ = now_ms; }

 private:
  const RemoteNodeStatus* remoteNodeById(const RemoteNodeStatus* remote_statuses, size_t remote_count,
                                         uint8_t node_id) const;
  Team ownerForNode(uint8_t node_id, const MatchConfig& match_config, const LocalNodeStatus& local_status,
                    const RemoteNodeStatus* remote_statuses, size_t remote_count,
                    NodeConnectivityState& connectivity) const;
  void applyTimedMode(const MatchConfig& match_config, const LocalNodeStatus& local_status,
                      const Team* observed_owners, const MatchProgress* remote_progress,
                      GlobalMatchState& next_state, uint32_t now_ms);
  void resetDerivedState(const MatchConfig& match_config, uint32_t now_ms);
  bool matchConfigChanged(const MatchConfig& match_config) const;
  void resetEscalationTracking(uint32_t now_ms);
  void copyObjectiveAvailability(GlobalMatchState& next_state) const;
  MatchStateQuality evaluateGlobalQuality(const MatchConfig& match_config,
                                          const NodeConnectivityState* observed_connectivity,
                                          GlobalMatchState& next_state) const;
  Team evaluateSuperiorityOwner(const GlobalMatchState& next_state) const;
  uint8_t selectEscalationDisableTarget(const MatchConfig& match_config, Team superiority_owner,
                                        const Team* observed_owners) const;
  void applyEscalationMode(const MatchConfig& match_config, const Team* observed_owners,
                           const NodeConnectivityState* observed_connectivity,
                           GlobalMatchState& next_state, uint32_t now_ms);
  void refreshEscalationCounts(const MatchConfig& match_config, const Team* observed_owners,
                               const NodeConnectivityState* observed_connectivity,
                               GlobalMatchState& next_state) const;
  bool applyTicketDrain(const MatchConfig& match_config, GlobalMatchState& next_state,
                        uint32_t now_ms);

  uint8_t local_node_id_ = 0;
  MatchConfig current_config_{};
  GlobalMatchState global_state_{};
  ObjectiveAvailability objective_availability_by_node_[constants::kMaxNetworkNodes]{};
  Team escalation_superiority_owner_ = Team::None;
  uint32_t escalation_hold_elapsed_ms_ = 0;
  uint32_t last_escalation_tick_ms_ = 0;
  uint32_t last_drain_tick_ms_ = 0;
  GlobalSuperiorityState last_drain_source_ = GlobalSuperiorityState::None;
  uint32_t last_progress_tick_ms_ = 0;
};

}  // namespace iop
