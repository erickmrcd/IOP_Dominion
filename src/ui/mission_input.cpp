#include "ui/mission_input.h"

namespace iop {

void MissionInput::begin() {
  fixed_army_ = false;
  resetForm();
}

void MissionInput::begin(const MissionArmy fixed_army) {
  fixed_army_ = true;
  fixed_army_value_ = fixed_army;
  resetForm();
}

void MissionInput::resetForm() {
  stage_ = MissionInputStage::Overview;
  notice_ = MissionNotice::None;
  coordinate_length_ = password_length_ = 0;
  coordinates_[0] = password_[0] = '\0';
  selected_point_ = kNoMissionPoint;
  army_choice_ = fixed_army_ ? (fixed_army_value_ == MissionArmy::USA ? '1' : '2') : '\0';
}

void MissionInput::open(DownloadMission& mission, const uint32_t now_ms) {
  mission.pause(now_ms);
  resetForm();
  if (fixed_army_) {
    mission.selectArmy(fixed_army_value_, now_ms);
    stage_ = MissionInputStage::Coordinates;
  } else stage_ = MissionInputStage::Army;
}

void MissionInput::cancel(DownloadMission& mission, const uint32_t now_ms) {
  const bool paused = mission.pause(now_ms);
  resetForm();
  if (paused) notice_ = MissionNotice::Paused;
}

void MissionInput::onKey(const char key, DownloadMission& mission, const uint32_t now_ms) {
  if (key >= '0' && key <= '9') {
    if (stage_ == MissionInputStage::Overview) open(mission, now_ms);
    if (stage_ == MissionInputStage::Army) {
      if (key == '1' || key == '2') {
        army_choice_ = key;
        notice_ = MissionNotice::None;
      } else notice_ = MissionNotice::ChooseArmy;
      return;
    }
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
    if (stage_ == MissionInputStage::Army) { resetForm(); return; }
    char* buffer = stage_ == MissionInputStage::Coordinates ? coordinates_ : password_;
    uint8_t& length = stage_ == MissionInputStage::Coordinates ? coordinate_length_ : password_length_;
    notice_ = MissionNotice::None;
    if (length > 0) { buffer[--length] = '\0'; return; }
    if (stage_ == MissionInputStage::Password) {
      stage_ = MissionInputStage::Coordinates;
      selected_point_ = kNoMissionPoint;
    } else {
      if (fixed_army_) resetForm();
      else {
        stage_ = MissionInputStage::Army;
        army_choice_ = '\0';
      }
    }
    return;
  }
  if (key != '#') return;
  if (stage_ == MissionInputStage::Overview) { open(mission, now_ms); return; }
  if (stage_ == MissionInputStage::Army) {
    if (army_choice_ == '\0') { notice_ = MissionNotice::ChooseArmy; return; }
    mission.selectArmy(army_choice_ == '1' ? MissionArmy::USA : MissionArmy::ESP, now_ms);
    stage_ = MissionInputStage::Coordinates;
    notice_ = MissionNotice::None;
    return;
  }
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
  resetForm();
  if (result == MissionStartResult::AlreadyComplete) notice_ = MissionNotice::AlreadyComplete;
  else if (result == MissionStartResult::Resumed) notice_ = MissionNotice::Resumed;
  else if (result == MissionStartResult::Started || result == MissionStartResult::AlreadyRunning)
    notice_ = MissionNotice::Started;
  else notice_ = MissionNotice::InvalidCoordinates;
}

void MissionInput::onArmyButton(const MissionArmy pressing_army, DownloadMission& mission,
                               const uint32_t now_ms) {
  if (!mission.interrupt(pressing_army, now_ms)) return;
  resetForm();
  notice_ = MissionNotice::Interrupted;
}

bool MissionInput::prepareArmy(const MissionArmy army, DownloadMission& mission,
                               const uint32_t now_ms) {
  if (fixed_army_ && army != fixed_army_value_) return false;
  if (mission.status().active_point != kNoMissionPoint || !mission.selectArmy(army, now_ms))
    return false;
  resetForm();
  army_choice_ = army == MissionArmy::USA ? '1' : '2';
  stage_ = MissionInputStage::Coordinates;
  return true;
}

MissionInputStage MissionInput::stage() const { return stage_; }
MissionNotice MissionInput::notice() const { return notice_; }
const char* MissionInput::coordinates() const { return coordinates_; }
uint8_t MissionInput::inputLength() const {
  return stage_ == MissionInputStage::Password ? password_length_ : coordinate_length_;
}
uint8_t MissionInput::selectedPoint() const { return selected_point_; }
char MissionInput::armyChoice() const { return army_choice_; }

}  // namespace iop
