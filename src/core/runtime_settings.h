#pragma once

#include "core/game_parameters.h"
#include "core/match_config.h"
#include "core/mission_types.h"

namespace iop {

constexpr uint8_t kAdminPinLength = 16;

struct RuntimeSettings {
  uint16_t revision = 1;
  GameModeType mode = GameModeType::DATA_DOWNLOAD;
  uint8_t active_nodes = 3;
  uint8_t small_map_threshold = 3;
  uint32_t superiority_hold_ms = 30000;
  uint32_t disable_warning_ms = 5000;
  uint16_t team_tickets = 100;
  uint8_t drain_step = 1;
  uint32_t drain_interval_ms = 5000;
  uint32_t hill_hold_ms = config::game::kDefaultHillHoldMs;
  uint32_t rush_duration_ms = config::game::kDefaultRushDurationMs;
  LocalGameParameters local{};
  DownloadMissionConfig mission{};
  char admin_pin[kAdminPinLength + 1]{};
};

void buildDefaultRuntimeSettings(RuntimeSettings& settings);
const char* validateRuntimeSettings(const RuntimeSettings& settings);
void applyRuntimeSettingsToMatch(const RuntimeSettings& settings, MatchConfig& match);
void copyMatchToRuntimeSettings(const MatchConfig& match, RuntimeSettings& settings);

}  // namespace iop
