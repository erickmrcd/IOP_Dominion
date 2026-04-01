#include "core/global_match_state.h"

#include <string.h>

namespace iop {

void GlobalMatchStateModel::begin() {
  state_ = GlobalMatchState{};
}

bool GlobalMatchStateModel::update(const GlobalMatchState& engine_state,
                                   const NetworkHealthSummary& network_summary,
                                   const NodeRegistrySummary& registry_summary,
                                   const ControlSessionSnapshot& session_snapshot) {
  GlobalMatchState next_state = engine_state;
  next_state.lifecycle_state = session_snapshot.active_config.lifecycle_state;
  next_state.topology_preset = session_snapshot.active_config.topology_preset;
  next_state.fresh_nodes = registry_summary.fresh_nodes;
  next_state.stale_nodes = registry_summary.stale_nodes;
  next_state.offline_nodes = registry_summary.offline_nodes;
  next_state.observer_only_mode = session_snapshot.observer_only;
  next_state.pending_config_changes = session_snapshot.has_pending_changes;
  next_state.sync_pending = session_snapshot.config_push_requested ||
                            session_snapshot.match_start_requested ||
                            session_snapshot.match_stop_requested ||
                            session_snapshot.match_reset_requested;
  next_state.network_unstable = network_summary.degraded || registry_summary.degraded;
  next_state.control_messages_enabled = session_snapshot.control_messages_enabled;
  next_state.config_mismatch_detected =
      next_state.config_mismatch_detected || registry_summary.config_mismatch_detected;

  if (memcmp(&state_, &next_state, sizeof(state_)) == 0) {
    return false;
  }

  state_ = next_state;
  return true;
}

const GlobalMatchState& GlobalMatchStateModel::state() const {
  return state_;
}

}  // namespace iop
