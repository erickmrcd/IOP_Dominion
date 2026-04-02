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
              const RemoteNodeStatus* remote_statuses, size_t remote_count, uint32_t now_ms);

  const GlobalMatchState& state() const;

 private:
  const RemoteNodeStatus* remoteNodeById(const RemoteNodeStatus* remote_statuses, size_t remote_count,
                                         uint8_t node_id) const;
  Team ownerForNode(uint8_t node_id, const MatchConfig& match_config, const LocalNodeStatus& local_status,
                    const RemoteNodeStatus* remote_statuses, size_t remote_count,
                    NodeConnectivityState& connectivity) const;
  bool isNodeCapturable(uint8_t node_id, const MatchConfig& match_config,
                        const LocalNodeStatus& local_status, const RemoteNodeStatus* remote_statuses,
                        size_t remote_count) const;
  void resetDerivedState(const MatchConfig& match_config, uint32_t now_ms);
  bool matchConfigChanged(const MatchConfig& match_config) const;
  void resetScoreTracking();
  void applyEscalationScore(const MatchConfig& match_config, const Team* observed_owners,
                            const bool* observed_owner_valid, GlobalMatchState& next_state);
  bool applyTicketDrain(const MatchConfig& match_config, GlobalMatchState& next_state,
                        uint32_t now_ms);

  uint8_t local_node_id_ = 0;
  MatchConfig current_config_{};
  GlobalMatchState global_state_{};
  Team tracked_owner_by_node_[constants::kMaxNetworkNodes]{};
  bool tracked_owner_valid_by_node_[constants::kMaxNetworkNodes]{};
  uint32_t last_drain_tick_ms_ = 0;
  GlobalSuperiorityState last_drain_source_ = GlobalSuperiorityState::None;
};

}  // namespace iop
