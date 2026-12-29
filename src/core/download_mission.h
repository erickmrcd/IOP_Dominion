#pragma once

#include "core/mission_types.h"
#include "core/types.h"

namespace iop {

class DownloadMission {
 public:
  bool begin(const DownloadMissionConfig& config);
  bool update(uint32_t now_ms);
  bool pause(uint32_t now_ms);
  bool selectArmy(MissionArmy army, uint32_t now_ms);
  bool interrupt(MissionArmy pressing_army, uint32_t now_ms);
  MissionArmy army() const;
  const char* armyName(MissionArmy army) const;
  const char* pointCoordinates(uint8_t point) const;
  const char* pointName(uint8_t point) const;
  MissionStartResult start(const char* coordinates, const char* password, uint32_t now_ms);
  uint8_t findPoint(const char* coordinates) const;
  const DownloadMissionStatus& status() const;
  const DownloadMissionStatus& status(MissionArmy army) const;
  uint32_t remainingMs(uint8_t point) const;
  uint8_t completedCount() const;
  bool allComplete() const;
  bool demoCredentials() const;
  OutputFrame buildOutputFrame() const;

 private:
  DownloadMissionConfig config_{};
  DownloadMissionStatus army_status_[kMissionArmyCount]{};
  MissionArmy army_ = MissionArmy::USA;
  bool completed_light_[kMissionArmyCount]{};
  uint32_t last_update_ms_ = 0;
};

}  // namespace iop
