#include "ui/screen_main.h"

#include <stdio.h>

#include "config/node_config.h"

namespace iop {

void renderMainScreen(U8X8& display, const LocalNodeStatus& status,
                      const NetworkHealthSummary& network_summary,
                      const MatchConfig& match_config,
                      const GlobalMatchState& global_match_state) {
  char line0[17] = {0};
  char line1[17] = {0};
  char line2[17] = {0};

  snprintf(line0, sizeof(line0), "N%u %.5s %-4s%c", status.node_id, config::node::visibleName(),
           controlStateShortName(status.state), network_summary.degraded ? '!' : ' ');
  snprintf(line1, sizeof(line1), "OWN:%s ACT:%s", teamShortName(status.owner),
           teamShortName(status.active_team));
  if (match_config.game_mode == GameModeType::ESCALATION) {
    const uint32_t hold_seconds = global_match_state.superiority_hold_elapsed_ms / 1000UL;
    const char* superiority_label = superiorityShortName(global_match_state.superiority);
    snprintf(line2, sizeof(line2), "%-4s S:%s H%03lu", gameModeShortName(match_config.game_mode),
             superiority_label, static_cast<unsigned long>(hold_seconds));
  } else if (match_config.game_mode == GameModeType::KING_OF_THE_HILL) {
    snprintf(line2, sizeof(line2), "AZ%05lu RJ%05lu",
             static_cast<unsigned long>(global_match_state.progress.blue_hold_ms / 1000UL),
             static_cast<unsigned long>(global_match_state.progress.red_hold_ms / 1000UL));
  } else if (match_config.game_mode == GameModeType::RUSH_OR_SECTOR) {
    snprintf(line2, sizeof(line2), "RUSH %u/%u %05lus",
             global_match_state.progress.rush_sectors_taken, match_config.active_node_count,
             static_cast<unsigned long>((global_match_state.progress.rush_remaining_ms + 999UL) / 1000UL));
  } else {
    snprintf(line2, sizeof(line2), "%-4s A%u S:%s", gameModeShortName(match_config.game_mode),
             match_config.active_node_count, superiorityShortName(global_match_state.superiority));
  }

  display.drawString(0, 0, "                ");
  display.drawString(0, 1, "                ");
  display.drawString(0, 2, "                ");
  display.drawString(0, 0, line0);
  display.drawString(0, 1, line1);
  display.drawString(0, 2, line2);
}

}  // namespace iop
