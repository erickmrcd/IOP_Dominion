#include "ui/screen_mode_select.h"

#include <stdio.h>

namespace iop {

namespace {

void writeRow(U8X8& display, const uint8_t row, const char* text) {
  display.drawString(0, row, "                ");
  display.drawString(0, row, text);
}

}  // namespace

void renderModeSelectScreen(U8X8& display, const MatchConfig& match_config,
                            const ModeSelectorState& selector_state, const uint8_t mission_points) {
  char line1[17] = {0};
  char line2[17] = {0};
  char line3[17] = {0};
  char line4[17] = {0};

  snprintf(line1, sizeof(line1), "%cMODE %-4s",
           selector_state.field == ModeSelectionField::GameMode ? '>' : ' ',
           gameModeShortName(match_config.game_mode));
  snprintf(line2, sizeof(line2), "%cNODES %u",
           selector_state.field == ModeSelectionField::ActiveNodeCount ? '>' : ' ',
           match_config.active_node_count);
  if (match_config.game_mode == GameModeType::DATA_DOWNLOAD) {
    snprintf(line2, sizeof(line2), " PUNTOS %u", mission_points);
  } else if (match_config.game_mode == GameModeType::LOCAL_RELAY) {
    snprintf(line2, sizeof(line2), " PUNTOS 1 Y 2");
  }
  snprintf(line3, sizeof(line3), "%cLOCAL N%u",
           selector_state.field == ModeSelectionField::LocalNodeId ? '>' : ' ',
           match_config.local_node_id);
  snprintf(line4, sizeof(line4), "%cSAVE REV%u",
           selector_state.field == ModeSelectionField::Confirm ? '>' : ' ',
           match_config.config_revision);

  writeRow(display, 0, "MODE SELECT");
  writeRow(display, 1, line1);
  writeRow(display, 2, line2);
  writeRow(display, 3, line3);
  writeRow(display, 4, line4);
  writeRow(display, 5, "BLUE=CHANGE");
  writeRow(display, 6, "RED=NEXT");
  writeRow(display, 7, selector_state.field == ModeSelectionField::Confirm ? "BLUE=SAVE" : "");
}

}  // namespace iop
