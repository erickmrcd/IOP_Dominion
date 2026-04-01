#include "ui/screen_dashboard.h"

#include <stdio.h>

namespace iop {

void renderDashboardScreen(UiFrame& frame, const UiDataModel& data_model,
                           const UiNavigationState& navigation_state) {
  const ControlSessionSnapshot* session = data_model.control_session;
  const GlobalMatchState* global_state = data_model.global_state;
  const NodeRegistrySummary* registry_summary = data_model.registry_summary;
  const NetworkHealthSummary* network_summary = data_model.network_summary;

  snprintf(frame.title, sizeof(frame.title), "Organizer Dashboard");
  snprintf(frame.subtitle, sizeof(frame.subtitle), "%s  %s",
           session != nullptr ? gameModeShortName(session->active_config.game_mode) : "UNK",
           global_state != nullptr ? lifecycleStateShortName(global_state->lifecycle_state) : "CFG");

  frame.metric_count = 4;
  snprintf(frame.metrics[0].label, sizeof(frame.metrics[0].label), "Mode");
  snprintf(frame.metrics[0].value, sizeof(frame.metrics[0].value), "%s",
           session != nullptr ? gameModeShortName(session->active_config.game_mode) : "UNK");
  snprintf(frame.metrics[1].label, sizeof(frame.metrics[1].label), "Global");
  snprintf(frame.metrics[1].value, sizeof(frame.metrics[1].value), "%s/%s",
           global_state != nullptr ? matchQualityShortName(global_state->quality) : "UNK",
           global_state != nullptr ? superiorityShortName(global_state->superiority) : "-");
  snprintf(frame.metrics[2].label, sizeof(frame.metrics[2].label), "Nodes");
  snprintf(frame.metrics[2].value, sizeof(frame.metrics[2].value), "%u active",
           session != nullptr ? session->active_config.active_node_count : 0U);
  snprintf(frame.metrics[3].label, sizeof(frame.metrics[3].label), "Network");
  snprintf(frame.metrics[3].value, sizeof(frame.metrics[3].value), "%u/%u fresh",
           registry_summary != nullptr ? registry_summary->fresh_nodes : 0U,
           network_summary != nullptr ? network_summary->configured_nodes : 0U);

  frame.row_count = 4;
  snprintf(frame.rows[0].primary, sizeof(frame.rows[0].primary), "Mode selector");
  snprintf(frame.rows[0].secondary, sizeof(frame.rows[0].secondary), "Choose shared game mode");
  frame.rows[0].selected = (navigation_state.selected_index == 0U);
  snprintf(frame.rows[1].primary, sizeof(frame.rows[1].primary), "Match configuration");
  snprintf(frame.rows[1].secondary, sizeof(frame.rows[1].secondary), "Nodes, topology, timers");
  frame.rows[1].selected = (navigation_state.selected_index == 1U);
  snprintf(frame.rows[2].primary, sizeof(frame.rows[2].primary), "Node monitor");
  snprintf(frame.rows[2].secondary, sizeof(frame.rows[2].secondary), "Freshness and local state");
  frame.rows[2].selected = (navigation_state.selected_index == 2U);
  snprintf(frame.rows[3].primary, sizeof(frame.rows[3].primary), "Global status");
  snprintf(frame.rows[3].secondary, sizeof(frame.rows[3].secondary), "Territory, tickets, alerts");
  frame.rows[3].selected = (navigation_state.selected_index == 3U);

  frame.action_count = 4;
  frame.actions[0].action = UiNavigationAction::OpenModeSelect;
  snprintf(frame.actions[0].label, sizeof(frame.actions[0].label), "Modes");
  frame.actions[1].action = UiNavigationAction::OpenMatchConfig;
  snprintf(frame.actions[1].label, sizeof(frame.actions[1].label), "Config");
  frame.actions[2].action = UiNavigationAction::OpenNodeMonitor;
  snprintf(frame.actions[2].label, sizeof(frame.actions[2].label), "Monitor");
  frame.actions[3].action = UiNavigationAction::OpenGlobalStatus;
  snprintf(frame.actions[3].label, sizeof(frame.actions[3].label), "Global");

  snprintf(frame.footer, sizeof(frame.footer), "Sync %s  Pending %s",
           session != nullptr ? syncStateShortName(session->sync_state) : "UNK",
           (session != nullptr && session->has_pending_changes) ? "YES" : "NO");
}

}  // namespace iop
