#include "core/runtime_settings.h"

#include <string.h>

#include "config/bluetooth_config.h"
#include "config/node_config.h"
#include "core/download_mission.h"

namespace iop {

void buildDefaultRuntimeSettings(RuntimeSettings& settings) {
  const auto& node = config::node::current();
  settings = RuntimeSettings{};
  settings.mode = node.default_game_mode;
  settings.active_nodes = node.default_active_node_count;
  settings.small_map_threshold = node.small_map_threshold;
  settings.superiority_hold_ms = node.superiority_hold_ms;
  settings.disable_warning_ms = node.disable_warning_ms;
  settings.team_tickets = node.initial_team_tickets;
  settings.drain_step = node.superiority_drain_step;
  settings.drain_interval_ms = node.superiority_drain_interval_ms;
  settings.local = {node.capture_hold_ms, node.neutralize_hold_ms,
                    node.token_duration_ms, node.total_tokens};
  settings.mission = *node.download_mission;
  strcpy(settings.admin_pin, config::bluetooth::kDefaultAdminPin);
}

const char* validateRuntimeSettings(const RuntimeSettings& settings) {
  if (settings.revision == 0) return "REVISION";
  if (settings.mode < GameModeType::ESCALATION || settings.mode > GameModeType::LOCAL_RELAY)
    return "MODE";
  if (settings.mode == GameModeType::LOCAL_RELAY &&
      (settings.active_nodes != 2 || config::node::current().node_id > 2 ||
       config::node::current().node_id == 0)) return "NODES";
  if (settings.active_nodes == 0 || settings.active_nodes > config::node::maxActiveNodes() ||
      settings.small_map_threshold == 0 || settings.small_map_threshold > constants::kMaxNetworkNodes)
    return "NODES";
  const auto validTime = [](uint32_t value) { return value >= 100 && value <= 86400000UL; };
  if (!validTime(settings.local.capture_hold_ms) || !validTime(settings.local.neutralize_hold_ms) ||
      !validTime(settings.local.token_duration_ms) || !validTime(settings.superiority_hold_ms) ||
      !validTime(settings.drain_interval_ms) || !validTime(settings.hill_hold_ms) ||
      !validTime(settings.rush_duration_ms) || settings.disable_warning_ms > settings.superiority_hold_ms ||
      settings.local.total_tokens == 0 || settings.team_tickets == 0 || settings.drain_step == 0)
    return "PARAMETERS";
  if (!validTime(settings.mission.download_duration_ms)) return "DURATION";
  DownloadMission validation;
  if (!validation.begin(settings.mission)) return "MISSION";
  size_t pin_length = 0;
  for (; pin_length <= kAdminPinLength; ++pin_length) {
    const char c = settings.admin_pin[pin_length];
    if (c == '\0') break;
    if (c < '0' || c > '9') return "PIN";
  }
  if (pin_length < 6 || pin_length > kAdminPinLength) return "PIN";
  return nullptr;
}

void applyRuntimeSettingsToMatch(const RuntimeSettings& settings, MatchConfig& match) {
  setGameMode(match, settings.mode);
  setActiveNodeCount(match, settings.active_nodes);
  match.small_map_threshold = settings.small_map_threshold;
  match.superiority_hold_ms = settings.superiority_hold_ms;
  match.disable_warning_ms = settings.disable_warning_ms;
  match.initial_team_tickets = settings.team_tickets;
  match.current_blue_tickets = match.current_red_tickets = settings.team_tickets;
  match.superiority_drain_step = settings.drain_step;
  match.superiority_drain_interval_ms = settings.drain_interval_ms;
  match.hill_hold_ms = settings.hill_hold_ms;
  match.rush_duration_ms = settings.rush_duration_ms;
  const bool relay = settings.mode == GameModeType::LOCAL_RELAY;
  match.local_token_count = relay ? config::game::kRelayTokens : settings.local.total_tokens;
  match.local_token_duration_ms = relay ? config::game::kRelayTokenMs : settings.local.token_duration_ms;
}

void copyMatchToRuntimeSettings(const MatchConfig& match, RuntimeSettings& settings) {
  settings.revision = match.config_revision;
  settings.mode = match.game_mode;
  settings.active_nodes = match.active_node_count;
  settings.small_map_threshold = match.small_map_threshold;
  settings.superiority_hold_ms = match.superiority_hold_ms;
  settings.disable_warning_ms = match.disable_warning_ms;
  settings.team_tickets = match.initial_team_tickets;
  settings.drain_step = match.superiority_drain_step;
  settings.drain_interval_ms = match.superiority_drain_interval_ms;
  settings.hill_hold_ms = match.hill_hold_ms;
  settings.rush_duration_ms = match.rush_duration_ms;
}

}  // namespace iop
