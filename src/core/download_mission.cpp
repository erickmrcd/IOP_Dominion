#include "core/download_mission.h"

#include <stddef.h>
#include <string.h>
#include <stdio.h>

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

bool validDisplayName(const char* name, const size_t max_length) {
  for (size_t i = 0; i <= max_length; ++i) {
    const char c = name[i];
    if (c == '\0') return i > 0;
    const bool alphanumeric = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                              (c >= '0' && c <= '9');
    if (!alphanumeric && (i == 0 || (c != ' ' && c != '-' && c != '_' && c != '.' && c != '/')))
      return false;
  }
  return false;
}

}  // namespace

bool DownloadMission::begin(const DownloadMissionConfig& config) {
  for (auto& status : army_status_) status = DownloadMissionStatus{};
  for (auto& light : completed_light_) light = false;
  army_ = MissionArmy::USA;
  config_ = DownloadMissionConfig{};
  last_update_ms_ = 0;
  if (config.point_count == 0 || config.point_count > kMaxMissionPoints ||
      config.download_duration_ms == 0) return false;
  for (const auto& name : config.army_names)
    if (!validDisplayName(name, kMissionArmyNameLength)) return false;
  for (uint8_t i = 0; i < config.point_count; ++i) {
    if (!numericValue(config.points[i].coordinates, sizeof(config.points[i].coordinates)) ||
        !numericValue(config.points[i].password, sizeof(config.points[i].password)) ||
        (config.points[i].name[0] != '\0' &&
         !validDisplayName(config.points[i].name, kMissionPointNameLength))) return false;
    for (uint8_t j = 0; j < i; ++j) {
      if (strcmp(config.points[i].coordinates, config.points[j].coordinates) == 0) return false;
    }
  }
  config_ = config;
  for (uint8_t i = 0; i < config_.point_count; ++i)
    if (config_.points[i].name[0] == '\0')
      snprintf(config_.points[i].name, sizeof(config_.points[i].name), "P%u", i + 1U);
  for (auto& status : army_status_) {
    status.configured = true;
    status.point_count = config.point_count;
    status.duration_ms = config.download_duration_ms;
  }
  return true;
}

OutputFrame DownloadMission::buildOutputFrame() const {
  OutputFrame frame{};
  const auto& current = status();
  if (!current.configured) return frame;
  if (current.active_point < current.point_count &&
      current.points[current.active_point].state == MissionPointState::Downloading) {
    frame.blue_area_light_blink = army_ == MissionArmy::USA;
    frame.red_area_light_blink = army_ == MissionArmy::ESP;
  } else if (completed_light_[static_cast<uint8_t>(army_)]) {
    frame.blue_area_light_on = army_ == MissionArmy::USA;
    frame.red_area_light_on = army_ == MissionArmy::ESP;
  }
  return frame;
}

bool DownloadMission::update(const uint32_t now_ms) {
  auto& current = army_status_[static_cast<uint8_t>(army_)];
  if (current.active_point == kNoMissionPoint) return false;
  MissionPointProgress& point = current.points[current.active_point];
  const uint32_t delta_ms = now_ms - last_update_ms_;
  last_update_ms_ = now_ms;
  const uint32_t remaining_ms = current.duration_ms - point.elapsed_ms;
  if (delta_ms >= remaining_ms) {
    point.elapsed_ms = current.duration_ms;
    point.state = MissionPointState::Complete;
    current.active_point = kNoMissionPoint;
    completed_light_[static_cast<uint8_t>(army_)] = true;
    return true;
  }
  point.elapsed_ms += delta_ms;
  return false;
}

bool DownloadMission::pause(const uint32_t now_ms) {
  auto& current = army_status_[static_cast<uint8_t>(army_)];
  const bool completed = update(now_ms);
  if (current.active_point == kNoMissionPoint) return completed;
  MissionPointProgress& point = current.points[current.active_point];
  point.state = MissionPointState::Paused;
  current.active_point = kNoMissionPoint;
  return true;
}

uint8_t DownloadMission::findPoint(const char* coordinates) const {
  if (!status().configured || !numericValue(coordinates, kMissionCoordinateLength + 1U)) {
    return kNoMissionPoint;
  }
  for (uint8_t i = 0; i < config_.point_count; ++i) {
    if (strcmp(config_.points[i].coordinates, coordinates) == 0) return i;
  }
  return kNoMissionPoint;
}

MissionStartResult DownloadMission::start(const char* coordinates, const char* password,
                                         const uint32_t now_ms) {
  auto& current = army_status_[static_cast<uint8_t>(army_)];
  update(now_ms);
  if (!current.configured) return MissionStartResult::InvalidConfiguration;
  const uint8_t index = findPoint(coordinates);
  if (index == kNoMissionPoint) return MissionStartResult::InvalidCoordinates;
  if (!numericValue(password, kMissionPasswordLength + 1U) ||
      strcmp(password, config_.points[index].password) != 0) {
    return MissionStartResult::InvalidPassword;
  }
  if (current.points[index].state == MissionPointState::Complete) {
    return MissionStartResult::AlreadyComplete;
  }
  if (index == current.active_point) return MissionStartResult::AlreadyRunning;
  pause(now_ms);
  const bool resumed = current.points[index].state == MissionPointState::Paused;
  current.points[index].state = MissionPointState::Downloading;
  completed_light_[static_cast<uint8_t>(army_)] = false;
  current.active_point = index;
  last_update_ms_ = now_ms;
  return resumed ? MissionStartResult::Resumed : MissionStartResult::Started;
}

bool DownloadMission::selectArmy(const MissionArmy army, const uint32_t now_ms) {
  if (army != MissionArmy::USA && army != MissionArmy::ESP) return false;
  if (army != army_) pause(now_ms);
  army_ = army;
  return true;
}

bool DownloadMission::interrupt(const MissionArmy pressing_army, const uint32_t now_ms) {
  if ((pressing_army != MissionArmy::USA && pressing_army != MissionArmy::ESP) ||
      pressing_army == army_) return false;
  // Al llegar al plazo, la finalizacion tiene prioridad sobre una interrupcion tardia.
  update(now_ms);
  if (status().active_point == kNoMissionPoint) return false;
  return pause(now_ms);
}

MissionArmy DownloadMission::army() const { return army_; }

const char* DownloadMission::armyName(const MissionArmy army) const {
  return config_.army_names[army == MissionArmy::ESP ? 1 : 0];
}

const char* DownloadMission::pointCoordinates(const uint8_t point) const {
  return point < config_.point_count ? config_.points[point].coordinates : "";
}

const char* DownloadMission::pointName(const uint8_t point) const {
  return point < config_.point_count ? config_.points[point].name : "";
}

const DownloadMissionStatus& DownloadMission::status() const { return status(army_); }

const DownloadMissionStatus& DownloadMission::status(const MissionArmy army) const {
  return army_status_[army == MissionArmy::ESP ? 1 : 0];
}

uint32_t DownloadMission::remainingMs(const uint8_t point) const {
  return point < status().point_count ? status().duration_ms - status().points[point].elapsed_ms : 0;
}

uint8_t DownloadMission::completedCount() const {
  uint8_t count = 0;
  for (uint8_t i = 0; i < status().point_count; ++i) {
    if (status().points[i].state == MissionPointState::Complete) ++count;
  }
  return count;
}

bool DownloadMission::allComplete() const {
  return status().configured && completedCount() == status().point_count;
}

bool DownloadMission::demoCredentials() const { return config_.demo_credentials; }

}  // namespace iop
