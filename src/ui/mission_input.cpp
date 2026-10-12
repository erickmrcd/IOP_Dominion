#include "ui/mission_input.h"

namespace iop {

void MissionInput::begin() {
  stage_ = MissionInputStage::Overview;
  notice_ = MissionNotice::None;
  coordinate_length_ = password_length_ = 0;
  coordinates_[0] = password_[0] = '\0';
  selected_point_ = kNoMissionPoint;
}

void MissionInput::open(DownloadMission& mission, const uint32_t now_ms) {
  mission.pause(now_ms);
  begin();
  stage_ = MissionInputStage::Coordinates;
}

void MissionInput::cancel(DownloadMission& mission, const uint32_t now_ms) {
  const bool paused = mission.pause(now_ms);
  begin();
  if (paused) notice_ = MissionNotice::Paused;
}

void MissionInput::onKey(const char key, DownloadMission& mission, const uint32_t now_ms) {
  if (key >= '0' && key <= '9') {
    if (stage_ == MissionInputStage::Overview) open(mission, now_ms);
    char* buffer = stage_ == MissionInputStage::Coordinates ? coordinates_ : password_;
    uint8_t& length = stage_ == MissionInputStage::Coordinates ? coordinate_length_ : password_length_;
    const uint8_t capacity = stage_ == MissionInputStage::Coordinates
                                 ? kMissionCoordinateLength : kMissionPasswordLength;
    if (length == capacity) { notice_ = MissionNotice::InputFull; return; }
    buffer[length++] = key;
    buffer[length] = '\0';
    notice_ = MissionNotice::None;
    return;
  }
  if (key == '*') {
    if (stage_ == MissionInputStage::Overview) { cancel(mission, now_ms); return; }
    char* buffer = stage_ == MissionInputStage::Coordinates ? coordinates_ : password_;
    uint8_t& length = stage_ == MissionInputStage::Coordinates ? coordinate_length_ : password_length_;
    notice_ = MissionNotice::None;
    if (length > 0) { buffer[--length] = '\0'; return; }
    if (stage_ == MissionInputStage::Password) {
      stage_ = MissionInputStage::Coordinates;
      selected_point_ = kNoMissionPoint;
    } else {
      begin();
    }
    return;
  }
  if (key != '#') return;
  if (stage_ == MissionInputStage::Overview) { open(mission, now_ms); return; }
  if (stage_ == MissionInputStage::Coordinates) {
    selected_point_ = mission.findPoint(coordinates_);
    if (selected_point_ == kNoMissionPoint) {
      notice_ = MissionNotice::InvalidCoordinates;
      return;
    }
    password_length_ = 0;
    password_[0] = '\0';
    stage_ = MissionInputStage::Password;
    notice_ = MissionNotice::None;
    return;
  }
  const MissionStartResult result = mission.start(coordinates_, password_, now_ms);
  password_length_ = 0;
  password_[0] = '\0';
  if (result == MissionStartResult::InvalidPassword) {
    notice_ = MissionNotice::InvalidPassword;
    return;
  }
  begin();
  if (result == MissionStartResult::AlreadyComplete) notice_ = MissionNotice::AlreadyComplete;
  else if (result == MissionStartResult::Resumed) notice_ = MissionNotice::Resumed;
  else if (result == MissionStartResult::Started || result == MissionStartResult::AlreadyRunning)
    notice_ = MissionNotice::Started;
  else notice_ = MissionNotice::InvalidCoordinates;
}

MissionInputStage MissionInput::stage() const { return stage_; }
MissionNotice MissionInput::notice() const { return notice_; }
const char* MissionInput::coordinates() const { return coordinates_; }
uint8_t MissionInput::inputLength() const {
  return stage_ == MissionInputStage::Password ? password_length_ : coordinate_length_;
}
uint8_t MissionInput::selectedPoint() const { return selected_point_; }

}  // namespace iop
