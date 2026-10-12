#pragma once

#include <stdint.h>

namespace iop {

constexpr uint8_t kMaxMissionPoints = 8;
constexpr uint8_t kMissionCoordinateLength = 20;
constexpr uint8_t kMissionPasswordLength = 12;
constexpr uint8_t kNoMissionPoint = UINT8_MAX;

struct MissionPointConfig {
  char coordinates[kMissionCoordinateLength + 1]{};
  char password[kMissionPasswordLength + 1]{};
};

struct DownloadMissionConfig {
  uint8_t point_count = 0;
  uint32_t download_duration_ms = 15UL * 60UL * 1000UL;
  bool demo_credentials = false;
  MissionPointConfig points[kMaxMissionPoints]{};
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

struct DownloadMissionStatus {
  bool configured = false;
  uint8_t point_count = 0;
  uint8_t active_point = kNoMissionPoint;
  uint32_t duration_ms = 0;
  MissionPointProgress points[kMaxMissionPoints]{};
};

}  // namespace iop
