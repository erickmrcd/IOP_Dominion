#include "ui/screen_capture.h"

#include <stdio.h>

#include "core/constants.h"

namespace iop {

namespace {

void buildBar(char* output, const uint8_t percent) {
  const uint8_t filled =
      static_cast<uint8_t>((percent * constants::kProgressBarWidth) / 100U);

  for (uint8_t i = 0; i < constants::kProgressBarWidth; ++i) {
    output[i] = (i < filled) ? '#' : '.';
  }
  output[constants::kProgressBarWidth] = '\0';
}

}  // namespace

void renderCaptureScreen(U8X8& display, const LocalNodeStatus& status,
                         const NetworkHealthSummary& network_summary,
                         const MatchConfig& match_config,
                         const GlobalMatchState& global_match_state) {
  char bar[constants::kProgressBarWidth + 1] = {0};
  char line4[17] = {0};
  const uint8_t progress =
      (status.state == ControlState::SIGNALING_CAPTURE_COMPLETE || isOwnedState(status.state))
          ? 100
          : status.capture_progress_percent;

  buildBar(bar, progress);

  if (status.degraded_mode) {
    snprintf(line4, sizeof(line4), "LOCAL DEGRADED");
  } else if (!network_summary.local_transport_ready && network_summary.distributed_enabled) {
    snprintf(line4, sizeof(line4), "NET LOCAL FAIL");
  } else if (global_match_state.config_mismatch_detected) {
    snprintf(line4, sizeof(line4), "CFG MISMATCH");
  } else if (global_match_state.winner != Team::None) {
    snprintf(line4, sizeof(line4), "%s WINS %u-%u", teamLongName(global_match_state.winner),
             global_match_state.blue_score, global_match_state.red_score);
  } else if (!global_match_state.local_node_capturable) {
    snprintf(line4, sizeof(line4), "MODE LOCKED");
  } else if (network_summary.offline_nodes > 0) {
    snprintf(line4, sizeof(line4), "NET OFFLINE %u", network_summary.offline_nodes);
  } else if (network_summary.stale_nodes > 0) {
    snprintf(line4, sizeof(line4), "NET STALE %u", network_summary.stale_nodes);
  } else if (gameModeUsesGlobalScore(match_config.game_mode) &&
             (status.state == ControlState::NEUTRAL_IDLE || isOwnedState(status.state))) {
    snprintf(line4, sizeof(line4), "B%u R%u W%u %s", global_match_state.blue_score,
             global_match_state.red_score, global_match_state.winning_score,
             matchQualityShortName(global_match_state.quality));
  } else if (status.state == ControlState::BLUE_OWNED &&
             gameModeUsesTicketDrain(match_config.game_mode)) {
    snprintf(line4, sizeof(line4), "BT%03u RT%03u", global_match_state.blue_tickets_remaining,
             global_match_state.red_tickets_remaining);
  } else if (status.state == ControlState::RED_OWNED &&
             gameModeUsesTicketDrain(match_config.game_mode)) {
    snprintf(line4, sizeof(line4), "BT%03u RT%03u", global_match_state.blue_tickets_remaining,
             global_match_state.red_tickets_remaining);
  } else if (status.state == ControlState::SIGNALING_CAPTURE_COMPLETE) {
    snprintf(line4, sizeof(line4), "CAPTURE LOCKED");
  } else if (status.state == ControlState::NEUTRAL_IDLE) {
    snprintf(line4, sizeof(line4), "%-4s T%03u %s", gameModeShortName(match_config.game_mode),
             status.token_count, matchQualityShortName(global_match_state.quality));
  } else {
    snprintf(line4, sizeof(line4), "%s %03u%%", teamLongName(status.active_team), progress);
  }

  display.drawString(0, 3, bar);
  display.drawString(0, 4, "                ");
  display.drawString(0, 4, line4);
}

}  // namespace iop
