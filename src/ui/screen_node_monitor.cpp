#include "ui/screen_node_monitor.h"

#include <stdio.h>

namespace iop {

void renderNodeMonitorScreen(UiFrame& frame, const UiDataModel& data_model,
                             const UiNavigationState& navigation_state) {
  snprintf(frame.title, sizeof(frame.title), "Node Monitor");
  snprintf(frame.subtitle, sizeof(frame.subtitle), "Known nodes and freshness");

  frame.metric_count = 3;
  snprintf(frame.metrics[0].label, sizeof(frame.metrics[0].label), "Known");
  snprintf(frame.metrics[0].value, sizeof(frame.metrics[0].value), "%u",
           data_model.registry_summary != nullptr ? data_model.registry_summary->known_nodes : 0U);
  snprintf(frame.metrics[1].label, sizeof(frame.metrics[1].label), "Fresh");
  snprintf(frame.metrics[1].value, sizeof(frame.metrics[1].value), "%u",
           data_model.registry_summary != nullptr ? data_model.registry_summary->fresh_nodes : 0U);
  snprintf(frame.metrics[2].label, sizeof(frame.metrics[2].label), "Offline");
  snprintf(frame.metrics[2].value, sizeof(frame.metrics[2].value), "%u",
           data_model.registry_summary != nullptr ? data_model.registry_summary->offline_nodes : 0U);

  const size_t max_rows =
      (data_model.registry_count < constants::kMaxUiRows) ? data_model.registry_count
                                                          : constants::kMaxUiRows;
  frame.row_count = static_cast<uint8_t>(max_rows);
  for (uint8_t i = 0; i < frame.row_count; ++i) {
    const NodeRegistryEntry& entry = data_model.registry_entries[i];
    snprintf(frame.rows[i].primary, sizeof(frame.rows[i].primary), "N%u %s %s", entry.node_id,
             nodeRoleShortName(entry.role), remoteHealthShortName(entry.connectivity));
    snprintf(frame.rows[i].secondary, sizeof(frame.rows[i].secondary), "%s own %s age %lums",
             controlStateShortName(entry.reported_state), teamShortName(entry.owner),
             static_cast<unsigned long>(entry.freshness_ms));
    frame.rows[i].selected = (navigation_state.selected_index == i);
    frame.rows[i].attention = entry.connectivity == NodeConnectivityState::Offline ||
                              entry.connectivity == NodeConnectivityState::Stale;
  }

  frame.action_count = 3;
  frame.actions[0].action = UiNavigationAction::OpenGlobalStatus;
  snprintf(frame.actions[0].label, sizeof(frame.actions[0].label), "Global");
  frame.actions[1].action = UiNavigationAction::OpenMatchConfig;
  snprintf(frame.actions[1].label, sizeof(frame.actions[1].label), "Config");
  frame.actions[2].action = UiNavigationAction::Back;
  snprintf(frame.actions[2].label, sizeof(frame.actions[2].label), "Back");

  snprintf(frame.footer, sizeof(frame.footer), "Role, state, owner and freshness snapshot");
}

}  // namespace iop
