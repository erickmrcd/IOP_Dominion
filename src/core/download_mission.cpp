#include "core/download_mission.h"

#include <stddef.h>
#include <string.h>

namespace iop {
namespace {

bool numericValue(const char* text, const size_t capacity) {
  if (text == nullptr || text[0] == '\0') return false;
  for (size_t i = 0; i < capacity; ++i) {
    if (text[i] == '\0') return true;
    if (text[i] < '0' || text[i] > '9') return false;
  }
  return false;
}

}  // namespace

bool DownloadMission::begin(const DownloadMissionConfig& config) {
  status_ = DownloadMissionStatus{};
  config_ = DownloadMissionConfig{};
  last_update_ms_ = 0;
  if (config.point_count == 0 || config.point_count > kMaxMissionPoints ||
      config.download_duration_ms == 0) return false;
  for (uint8_t i = 0; i < config.point_count; ++i) {
    if (!numericValue(config.points[i].coordinates, sizeof(config.points[i].coordinates)) ||
        !numericValue(config.points[i].password, sizeof(config.points[i].password))) return false;
    for (uint8_t j = 0; j < i; ++j) {
      if (strcmp(config.points[i].coordinates, config.points[j].coordinates) == 0) return false;
    }
  }
  config_ = config;
  status_.configured = true;
  status_.point_count = config.point_count;
  status_.duration_ms = config.download_duration_ms;
  return true;
}

bool DownloadMission::update(const uint32_t now_ms) {
  if (status_.active_point == kNoMissionPoint) return false;
  MissionPointProgress& point = status_.points[status_.active_point];
  const uint32_t delta_ms = now_ms - last_update_ms_;
  last_update_ms_ = now_ms;
  const uint32_t remaining_ms = status_.duration_ms - point.elapsed_ms;
  if (delta_ms >= remaining_ms) {
    point.elapsed_ms = status_.duration_ms;
    point.state = MissionPointState::Complete;
    status_.active_point = kNoMissionPoint;
    return true;
  }
  point.elapsed_ms += delta_ms;
  return false;
}

bool DownloadMission::pause(const uint32_t now_ms) {
  const bool completed = update(now_ms);
  if (status_.active_point == kNoMissionPoint) return completed;
  MissionPointProgress& point = status_.points[status_.active_point];
  point.state = MissionPointState::Paused;
  status_.active_point = kNoMissionPoint;
  return true;
}

uint8_t DownloadMission::findPoint(const char* coordinates) const {
  if (!status_.configured || !numericValue(coordinates, kMissionCoordinateLength + 1U)) {
    return kNoMissionPoint;
  }
  for (uint8_t i = 0; i < config_.point_count; ++i) {
    if (strcmp(config_.points[i].coordinates, coordinates) == 0) return i;
  }
  return kNoMissionPoint;
}

MissionStartResult DownloadMission::start(const char* coordinates, const char* password,
                                         const uint32_t now_ms) {
  update(now_ms);
  if (!status_.configured) return MissionStartResult::InvalidConfiguration;
  const uint8_t index = findPoint(coordinates);
  if (index == kNoMissionPoint) return MissionStartResult::InvalidCoordinates;
  if (!numericValue(password, kMissionPasswordLength + 1U) ||
      strcmp(password, config_.points[index].password) != 0) {
    return MissionStartResult::InvalidPassword;
  }
  if (status_.points[index].state == MissionPointState::Complete) {
    return MissionStartResult::AlreadyComplete;
  }
  if (index == status_.active_point) return MissionStartResult::AlreadyRunning;
  pause(now_ms);
  const bool resumed = status_.points[index].state == MissionPointState::Paused;
  status_.points[index].state = MissionPointState::Downloading;
  status_.active_point = index;
  last_update_ms_ = now_ms;
  return resumed ? MissionStartResult::Resumed : MissionStartResult::Started;
}

const DownloadMissionStatus& DownloadMission::status() const { return status_; }

uint32_t DownloadMission::remainingMs(const uint8_t point) const {
  return point < status_.point_count ? status_.duration_ms - status_.points[point].elapsed_ms : 0;
}

uint8_t DownloadMission::completedCount() const {
  uint8_t count = 0;
  for (uint8_t i = 0; i < status_.point_count; ++i) {
    if (status_.points[i].state == MissionPointState::Complete) ++count;
  }
  return count;
}

bool DownloadMission::allComplete() const {
  return status_.configured && completedCount() == status_.point_count;
}

bool DownloadMission::demoCredentials() const { return config_.demo_credentials; }

}  // namespace iop
