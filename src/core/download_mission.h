#pragma once

#include "core/mission_types.h"

namespace iop {

class DownloadMission {
 public:
  bool begin(const DownloadMissionConfig& config);
  bool update(uint32_t now_ms);
  bool pause(uint32_t now_ms);
  MissionStartResult start(const char* coordinates, const char* password, uint32_t now_ms);
  uint8_t findPoint(const char* coordinates) const;
  const DownloadMissionStatus& status() const;
  uint32_t remainingMs(uint8_t point) const;
  uint8_t completedCount() const;
  bool allComplete() const;
  bool demoCredentials() const;

 private:
  DownloadMissionConfig config_{};
  DownloadMissionStatus status_{};
  uint32_t last_update_ms_ = 0;
};

}  // namespace iop
