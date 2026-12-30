#include "ui/screen_capture.h"

#include <stdio.h>

#include "core/constants.h"
#include "core/match_config.h"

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
  const ObjectiveAvailability local_availability =
      objectiveAvailabilityForNode(global_match_state, status.node_id);
  const uint8_t progress =
      (status.state == ControlState::SIGNALING_CAPTURE_COMPLETE || isOwnedState(status.state))
          ? 100
          : status.capture_progress_percent;

  buildBar(bar, progress);

  if (global_match_state.winner != Team::None) {
    snprintf(line4, sizeof(line4), "%s WINS", teamLongName(global_match_state.winner));
  } else if (match_config.game_mode == GameModeType::KING_OF_THE_HILL) {
    const auto* node = findNodeDescriptor(match_config.topology, status.node_id);
    if (node != nullptr && node->is_hill) {
      snprintf(line4, sizeof(line4), "KOTH META %lus",
               static_cast<unsigned long>((match_config.hill_hold_ms + 999UL) / 1000UL));
    } else {
      snprintf(line4, sizeof(line4), "%s", global_match_state.superiority == GlobalSuperiorityState::Degraded
                 ? "KOTH SIN ENLACE" : "KOTH OBSERVADOR");
    }
  } else if (match_config.game_mode == GameModeType::RUSH_OR_SECTOR) {
    const auto* node = findNodeDescriptor(match_config.topology, status.node_id);
    if (local_availability == ObjectiveAvailability::Disabled)
      snprintf(line4, sizeof(line4), "SECTOR TOMADO");
    else if (!global_match_state.progress.running || global_match_state.degraded)
      snprintf(line4, sizeof(line4), "RUSH ESPERA RED");
    else if (node != nullptr && global_match_state.local_node_capturable)
      snprintf(line4, sizeof(line4), "SECTOR %u ACTIVO", node->sector_id);
    else
      snprintf(line4, sizeof(line4), "ESPERA SECTOR %u", global_match_state.progress.rush_sectors_taken + 1U);
  } else if (status.degraded_mode) {
    snprintf(line4, sizeof(line4), "LOCAL DEGRADED");
  } else if (!network_summary.local_transport_ready && network_summary.distributed_enabled) {
    snprintf(line4, sizeof(line4), "NET LOCAL FAIL");
  } else if (global_match_state.config_mismatch_detected) {
    snprintf(line4, sizeof(line4), "CFG MISMATCH");
  } else if (local_availability == ObjectiveAvailability::Disabled) {
    snprintf(line4, sizeof(line4), "OBJ DISABLED");
  } else if (local_availability == ObjectiveAvailability::WarningDisable) {
    snprintf(line4, sizeof(line4), "OBJ WARNING");
  } else if (!global_match_state.local_node_capturable) {
    snprintf(line4, sizeof(line4), "MODE LOCKED");
  } else if (network_summary.offline_nodes > 0) {
    snprintf(line4, sizeof(line4), "NET OFFLINE %u", network_summary.offline_nodes);
  } else if (network_summary.stale_nodes > 0) {
    snprintf(line4, sizeof(line4), "NET STALE %u", network_summary.stale_nodes);
  } else if (match_config.game_mode == GameModeType::ESCALATION &&
             global_match_state.global_quality != MatchStateQuality::Complete) {
    snprintf(line4, sizeof(line4), "SUP PAUSED %s",
             matchQualityShortName(global_match_state.global_quality));
  } else if (match_config.game_mode == GameModeType::ESCALATION &&
             global_match_state.superiority_owner != Team::None &&
             global_match_state.pending_disable_target_node_id != constants::kInvalidNodeId) {
    snprintf(line4, sizeof(line4), "SUP:%s T%u %03lus",
             teamShortName(global_match_state.superiority_owner),
             global_match_state.pending_disable_target_node_id,
             static_cast<unsigned long>(global_match_state.superiority_hold_elapsed_ms / 1000UL));
  } else if (match_config.game_mode == GameModeType::ESCALATION &&
             (status.state == ControlState::NEUTRAL_IDLE || isOwnedState(status.state))) {
    snprintf(line4, sizeof(line4), "OBJ %s A%u", objectiveAvailabilityShortName(local_availability),
             global_match_state.effective_active_node_count);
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
             status.token_count, matchQualityShortName(global_match_state.global_quality));
  } else {
    snprintf(line4, sizeof(line4), "%s %03u%%", teamLongName(status.active_team), progress);
  }

  display.drawString(0, 3, bar);
  display.drawString(0, 4, "                ");
  display.drawString(0, 4, line4);
}

}  // namespace iop
