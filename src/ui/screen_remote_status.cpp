#include "ui/screen_remote_status.h"

#include <stdio.h>

#include "core/match_config.h"

namespace iop {

namespace {

void drawLine(U8X8& display, const uint8_t row, const MatchConfig& match_config,
              const GlobalMatchState& global_match_state, const RemoteNodeStatus& status) {
  char line[17] = {0};
  const ObjectiveAvailability availability =
      objectiveAvailabilityForNode(global_match_state, status.node_id);

  if (!isNodeActiveInMatch(match_config, status.node_id)) {
    snprintf(line, sizeof(line), "R%u INACTIVE", status.node_id);
  } else if (availability == ObjectiveAvailability::Disabled) {
    snprintf(line, sizeof(line), "R%u DISABLED", status.node_id);
  } else if (availability == ObjectiveAvailability::WarningDisable) {
    snprintf(line, sizeof(line), "R%u WARNING", status.node_id);
  } else if (!status.ever_seen || status.health == NodeConnectivityState::Unknown) {
    snprintf(line, sizeof(line), "R%u UNKNOWN", status.node_id);
  } else if (status.self_test_active) {
    snprintf(line, sizeof(line), "R%u TEST %s", status.node_id,
             remoteHealthShortName(status.health));
  } else {
    snprintf(line, sizeof(line), "R%u %s %s%c", status.node_id,
             remoteHealthShortName(status.health), controlStateShortName(status.state),
             status.degraded_mode ? '!' : ' ');
  }

  display.drawString(0, row, "                ");
  display.drawString(0, row, line);
}

}  // namespace

void renderRemoteStatusScreen(U8X8& display, const LocalNodeStatus& local_status,
                              const NetworkHealthSummary& network_summary,
                              const MatchConfig& match_config,
                              const GlobalMatchState& global_match_state,
                              const RemoteNodeStatus* remote_statuses, const size_t remote_count) {
  uint8_t row = 5;

  for (size_t i = 0; i < remote_count && row < 8; ++i) {
    const RemoteNodeStatus& status = remote_statuses[i];
    if (status.node_id == local_status.node_id || status.node_id == 0) {
      continue;
    }

    drawLine(display, row, match_config, global_match_state, status);
    ++row;
  }

  if (row == 5) {
    display.drawString(0, row, "                ");
    display.drawString(0, row, network_summary.distributed_enabled ? "REMOTES WAIT" : "NET DISABLED");
    ++row;
  }

  while (row < 8) {
    display.drawString(0, row, "                ");
    ++row;
  }
}

}  // namespace iop
