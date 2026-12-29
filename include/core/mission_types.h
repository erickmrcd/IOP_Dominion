#pragma once

#include <stdint.h>

namespace iop {

constexpr uint8_t kMaxMissionPoints = 8;
constexpr uint8_t kMissionCoordinateLength = 20;
constexpr uint8_t kMissionPasswordLength = 12;
constexpr uint8_t kMissionPointNameLength = 16;
constexpr uint8_t kNoMissionPoint = UINT8_MAX;

enum class MissionArmy : uint8_t { USA, ESP };
constexpr uint8_t kMissionArmyCount = 2;
constexpr uint8_t kMissionArmyNameLength = 16;
constexpr const char* missionArmyCode(MissionArmy army) {
  return army == MissionArmy::USA ? "USA" : "ESP";
}

struct MissionPointConfig {
  char coordinates[kMissionCoordinateLength + 1]{};
  char password[kMissionPasswordLength + 1]{};
  char name[kMissionPointNameLength + 1]{};
};

struct DownloadMissionConfig {
  uint8_t point_count = 0;
  uint32_t download_duration_ms = 15UL * 60UL * 1000UL;
  bool demo_credentials = false;
  MissionPointConfig points[kMaxMissionPoints]{};
  char army_names[kMissionArmyCount][kMissionArmyNameLength + 1] = {"USOCOM", "MOE"};
};

enum class MissionPointState : uint8_t { Pending, Downloading, Paused, Complete };
enum class MissionStartResult : uint8_t {
  Started, Resumed, AlreadyRunning, AlreadyComplete, InvalidCoordinates, InvalidPassword,
  InvalidConfiguration
};

struct MissionPointProgress {
  MissionPointState state = MissionPointState::Pending;
  uint32_t elapsed_ms = 0;
};

constexpr uint8_t missionProgressPercent(const MissionPointProgress& point, uint32_t duration_ms) {
  return duration_ms == 0 ? 0 : static_cast<uint8_t>(
      static_cast<uint64_t>(point.elapsed_ms) * 100U / duration_ms);
}

struct DownloadMissionStatus {
  bool configured = false;
  uint8_t point_count = 0;
  uint8_t active_point = kNoMissionPoint;
  uint32_t duration_ms = 0;
  MissionPointProgress points[kMaxMissionPoints]{};
};

}  // namespace iop
