#include "ui/screen_global_status.h"

#include <stdio.h>

namespace iop {

void renderGlobalStatusScreen(UiFrame& frame, const UiDataModel& data_model,
                              const UiNavigationState& navigation_state) {
  const GlobalMatchState* global_state = data_model.global_state;

  snprintf(frame.title, sizeof(frame.title), "Global Match");
  snprintf(frame.subtitle, sizeof(frame.subtitle), "Derived distributed state");

  frame.metric_count = 5;
  snprintf(frame.metrics[0].label, sizeof(frame.metrics[0].label), "Superiority");
  snprintf(frame.metrics[0].value, sizeof(frame.metrics[0].value), "%s",
           global_state != nullptr ? superiorityShortName(global_state->superiority) : "-");
  snprintf(frame.metrics[1].label, sizeof(frame.metrics[1].label), "Quality");
  snprintf(frame.metrics[1].value, sizeof(frame.metrics[1].value), "%s",
           global_state != nullptr ? matchQualityShortName(global_state->quality) : "UNK");
  snprintf(frame.metrics[2].label, sizeof(frame.metrics[2].label), "Territory");
  snprintf(frame.metrics[2].value, sizeof(frame.metrics[2].value), "B%u R%u N%u",
           global_state != nullptr ? global_state->blue_owned_nodes : 0U,
           global_state != nullptr ? global_state->red_owned_nodes : 0U,
           global_state != nullptr ? global_state->neutral_nodes : 0U);
  snprintf(frame.metrics[3].label, sizeof(frame.metrics[3].label), "Tickets");
  snprintf(frame.metrics[3].value, sizeof(frame.metrics[3].value), "%u/%u",
           global_state != nullptr ? global_state->blue_tickets_remaining : 0U,
           global_state != nullptr ? global_state->red_tickets_remaining : 0U);
  snprintf(frame.metrics[4].label, sizeof(frame.metrics[4].label), "Alerts");
  snprintf(frame.metrics[4].value, sizeof(frame.metrics[4].value), "%s%s",
           (global_state != nullptr && global_state->network_unstable) ? "NET " : "",
           (global_state != nullptr && global_state->config_mismatch_detected) ? "CFG" : "NONE");

  frame.row_count = 4;
  snprintf(frame.rows[0].primary, sizeof(frame.rows[0].primary), "Topology");
  snprintf(frame.rows[0].secondary, sizeof(frame.rows[0].secondary), "%s",
           global_state != nullptr ? topologyPresetShortName(global_state->topology_preset) : "UNK");
  frame.rows[0].selected = (navigation_state.selected_index == 0U);
  snprintf(frame.rows[1].primary, sizeof(frame.rows[1].primary), "Lifecycle");
  snprintf(frame.rows[1].secondary, sizeof(frame.rows[1].secondary), "%s",
           global_state != nullptr ? lifecycleStateShortName(global_state->lifecycle_state) : "UNK");
  frame.rows[1].selected = (navigation_state.selected_index == 1U);
  snprintf(frame.rows[2].primary, sizeof(frame.rows[2].primary), "Observer mode");
  snprintf(frame.rows[2].secondary, sizeof(frame.rows[2].secondary), "%s",
           (global_state != nullptr && global_state->observer_only_mode) ? "Enabled" : "Disabled");
  frame.rows[2].selected = (navigation_state.selected_index == 2U);
  snprintf(frame.rows[3].primary, sizeof(frame.rows[3].primary), "Pending sync");
  snprintf(frame.rows[3].secondary, sizeof(frame.rows[3].secondary), "%s",
           (global_state != nullptr && global_state->sync_pending) ? "Queued" : "Idle");
  frame.rows[3].selected = (navigation_state.selected_index == 3U);

  frame.action_count = 4;
  frame.actions[0].action = UiNavigationAction::QueueMatchStart;
  snprintf(frame.actions[0].label, sizeof(frame.actions[0].label), "Start");
  frame.actions[1].action = UiNavigationAction::QueueMatchStop;
  snprintf(frame.actions[1].label, sizeof(frame.actions[1].label), "Stop");
  frame.actions[2].action = UiNavigationAction::QueueMatchReset;
  snprintf(frame.actions[2].label, sizeof(frame.actions[2].label), "Reset");
  frame.actions[3].action = UiNavigationAction::Back;
  snprintf(frame.actions[3].label, sizeof(frame.actions[3].label), "Back");

  snprintf(frame.footer, sizeof(frame.footer), "Network %s  Control %s",
           (global_state != nullptr && global_state->network_unstable) ? "DEGRADED" : "OK",
           (global_state != nullptr && global_state->control_messages_enabled) ? "ENABLED" : "OFF");
}

}  // namespace iop
