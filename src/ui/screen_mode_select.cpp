#include "ui/screen_mode_select.h"

#include <stdio.h>

namespace iop {

void renderModeSelectScreen(UiFrame& frame, const UiDataModel& data_model,
                            const UiNavigationState& navigation_state) {
  const ControlSessionSnapshot* session = data_model.control_session;
  const GameModeType active_mode =
      (session != nullptr) ? session->draft_config.game_mode : GameModeType::Unknown;
  static constexpr GameModeType kModes[] = {
      GameModeType::DOMINATION_SIMPLE, GameModeType::CONQUEST_SUPERIORITY,
      GameModeType::KING_OF_THE_HILL, GameModeType::RUSH_OR_SECTOR};

  snprintf(frame.title, sizeof(frame.title), "Mode Select");
  snprintf(frame.subtitle, sizeof(frame.subtitle), "Shared logical model");

  frame.metric_count = 2;
  snprintf(frame.metrics[0].label, sizeof(frame.metrics[0].label), "Draft");
  snprintf(frame.metrics[0].value, sizeof(frame.metrics[0].value), "%s", gameModeShortName(active_mode));
  snprintf(frame.metrics[1].label, sizeof(frame.metrics[1].label), "Topology");
  snprintf(frame.metrics[1].value, sizeof(frame.metrics[1].value), "%s",
           session != nullptr ? topologyPresetShortName(session->draft_config.topology_preset) : "UNK");

  frame.row_count = static_cast<uint8_t>(sizeof(kModes) / sizeof(kModes[0]));
  for (uint8_t i = 0; i < frame.row_count; ++i) {
    snprintf(frame.rows[i].primary, sizeof(frame.rows[i].primary), "%s", gameModeShortName(kModes[i]));
    snprintf(frame.rows[i].secondary, sizeof(frame.rows[i].secondary), "%s",
             (kModes[i] == active_mode) ? "Draft selection" : "Available");
    frame.rows[i].selected = (navigation_state.selected_index == i);
  }

  frame.action_count = 3;
  frame.actions[0].action = UiNavigationAction::OpenMatchConfig;
  snprintf(frame.actions[0].label, sizeof(frame.actions[0].label), "Config");
  frame.actions[1].action = UiNavigationAction::Back;
  snprintf(frame.actions[1].label, sizeof(frame.actions[1].label), "Back");
  frame.actions[2].action = UiNavigationAction::QueueConfigPush;
  snprintf(frame.actions[2].label, sizeof(frame.actions[2].label), "Push");

  snprintf(frame.footer, sizeof(frame.footer), "Prepared: DOM, CONQ, KOTH, RUSH");
}

}  // namespace iop
