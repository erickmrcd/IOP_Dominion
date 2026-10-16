#pragma once

#include "core/download_mission.h"

namespace iop {

enum class MissionInputStage : uint8_t { Overview, Army, Coordinates, Password };
enum class MissionNotice : uint8_t {
  None, Paused, Started, Resumed, InvalidCoordinates, InvalidPassword, AlreadyComplete, InputFull,
  ChooseArmy, Interrupted
};

class MissionInput {
 public:
  void begin();
  void begin(MissionArmy fixed_army);
  void open(DownloadMission& mission, uint32_t now_ms);
  void cancel(DownloadMission& mission, uint32_t now_ms);
  void onKey(char key, DownloadMission& mission, uint32_t now_ms);
  void onArmyButton(MissionArmy pressing_army, DownloadMission& mission, uint32_t now_ms);
  bool prepareArmy(MissionArmy army, DownloadMission& mission, uint32_t now_ms);
  MissionInputStage stage() const;
  MissionNotice notice() const;
  const char* coordinates() const;
  uint8_t inputLength() const;
  uint8_t selectedPoint() const;
  char armyChoice() const;

 private:
  void resetForm();
  bool fixed_army_ = false;
  MissionArmy fixed_army_value_ = MissionArmy::USA;
  MissionInputStage stage_ = MissionInputStage::Overview;
  MissionNotice notice_ = MissionNotice::None;
  char coordinates_[kMissionCoordinateLength + 1]{};
  char password_[kMissionPasswordLength + 1]{};
  uint8_t coordinate_length_ = 0;
  uint8_t password_length_ = 0;
  uint8_t selected_point_ = kNoMissionPoint;
  char army_choice_ = '\0';
};

}  // namespace iop
