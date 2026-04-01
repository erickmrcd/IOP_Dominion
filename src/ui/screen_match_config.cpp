#include "ui/screen_match_config.h"

#include <stdio.h>

namespace iop {

void renderMatchConfigScreen(UiFrame& frame, const UiDataModel& data_model,
                             const UiNavigationState& navigation_state) {
  const ControlSessionSnapshot* session = data_model.control_session;
  const MatchConfig* draft = (session != nullptr) ? &session->draft_config : nullptr;
  char active_ids[32]{};

  if (draft != nullptr) {
    size_t offset = 0;
    for (uint8_t i = 0; i < draft->active_node_count && offset < (sizeof(active_ids) - 1U); ++i) {
      const int written =
          snprintf(&active_ids[offset], sizeof(active_ids) - offset, i == 0 ? "%u" : ",%u",
                   draft->active_node_ids[i]);
      if (written <= 0) {
        break;
      }
      offset += static_cast<size_t>(written);
    }
  }

  snprintf(frame.title, sizeof(frame.title), "Match Config");
  snprintf(frame.subtitle, sizeof(frame.subtitle), "Draft configuration layer");

  frame.metric_count = 3;
  snprintf(frame.metrics[0].label, sizeof(frame.metrics[0].label), "Active nodes");
  snprintf(frame.metrics[0].value, sizeof(frame.metrics[0].value), "%u",
           draft != nullptr ? draft->active_node_count : 0U);
  snprintf(frame.metrics[1].label, sizeof(frame.metrics[1].label), "Tickets");
  snprintf(frame.metrics[1].value, sizeof(frame.metrics[1].value), "%u",
           draft != nullptr ? draft->initial_team_tickets : 0U);
  snprintf(frame.metrics[2].label, sizeof(frame.metrics[2].label), "Round");
  snprintf(frame.metrics[2].value, sizeof(frame.metrics[2].value), "%us",
           draft != nullptr ? draft->round_time_limit_seconds : 0U);

  frame.row_count = 6;
  snprintf(frame.rows[0].primary, sizeof(frame.rows[0].primary), "Mode");
  snprintf(frame.rows[0].secondary, sizeof(frame.rows[0].secondary), "%s",
           draft != nullptr ? gameModeShortName(draft->game_mode) : "UNK");
  frame.rows[0].selected = (navigation_state.selected_index == 0U);
  snprintf(frame.rows[1].primary, sizeof(frame.rows[1].primary), "Active IDs");
  snprintf(frame.rows[1].secondary, sizeof(frame.rows[1].secondary), "[%s]  count %u",
           draft != nullptr ? active_ids : "-", draft != nullptr ? draft->active_node_count : 0U);
  frame.rows[1].selected = (navigation_state.selected_index == 1U);
  snprintf(frame.rows[2].primary, sizeof(frame.rows[2].primary), "Topology preset");
  snprintf(frame.rows[2].secondary, sizeof(frame.rows[2].secondary), "%s",
           draft != nullptr ? topologyPresetShortName(draft->topology_preset) : "UNK");
  frame.rows[2].selected = (navigation_state.selected_index == 2U);
  snprintf(frame.rows[3].primary, sizeof(frame.rows[3].primary), "Timers");
  snprintf(frame.rows[3].secondary, sizeof(frame.rows[3].secondary), "Prep %us  Round %us",
           draft != nullptr ? draft->preparation_time_seconds : 0U,
           draft != nullptr ? draft->round_time_limit_seconds : 0U);
  frame.rows[3].selected = (navigation_state.selected_index == 3U);
  snprintf(frame.rows[4].primary, sizeof(frame.rows[4].primary), "Flags");
  snprintf(frame.rows[4].secondary, sizeof(frame.rows[4].secondary), "Observer %s  Push %s",
           (draft != nullptr && draft->observer_only_mode) ? "ON" : "OFF",
           (draft != nullptr && draft->config_push_enabled) ? "ON" : "OFF");
  frame.rows[4].selected = (navigation_state.selected_index == 4U);
  snprintf(frame.rows[5].primary, sizeof(frame.rows[5].primary), "Lifecycle");
  snprintf(frame.rows[5].secondary, sizeof(frame.rows[5].secondary), "%s",
           draft != nullptr ? lifecycleStateShortName(draft->lifecycle_state) : "UNK");
  frame.rows[5].selected = (navigation_state.selected_index == 5U);

  frame.action_count = 4;
  frame.actions[0].action = UiNavigationAction::OpenModeSelect;
  snprintf(frame.actions[0].label, sizeof(frame.actions[0].label), "Modes");
  frame.actions[1].action = UiNavigationAction::QueueConfigPush;
  snprintf(frame.actions[1].label, sizeof(frame.actions[1].label), "Push");
  frame.actions[2].action = UiNavigationAction::QueueMatchStart;
  snprintf(frame.actions[2].label, sizeof(frame.actions[2].label), "Start");
  frame.actions[3].action = UiNavigationAction::Back;
  snprintf(frame.actions[3].label, sizeof(frame.actions[3].label), "Back");

  snprintf(frame.footer, sizeof(frame.footer), "Draft rev %u  Pending %s",
           draft != nullptr ? draft->config_revision : 0U,
           (session != nullptr && session->has_pending_changes) ? "YES" : "NO");
}

}  // namespace iop
