#pragma once

#include "core/download_mission.h"

namespace iop {

enum class MissionInputStage : uint8_t { Overview, Coordinates, Password };
enum class MissionNotice : uint8_t {
  None, Paused, Started, Resumed, InvalidCoordinates, InvalidPassword, AlreadyComplete, InputFull
};

class MissionInput {
 public:
  void begin();
  void open(DownloadMission& mission, uint32_t now_ms);
  void cancel(DownloadMission& mission, uint32_t now_ms);
  void onKey(char key, DownloadMission& mission, uint32_t now_ms);
  MissionInputStage stage() const;
  MissionNotice notice() const;
  const char* coordinates() const;
  uint8_t inputLength() const;
  uint8_t selectedPoint() const;

 private:
  MissionInputStage stage_ = MissionInputStage::Overview;
  MissionNotice notice_ = MissionNotice::None;
  char coordinates_[kMissionCoordinateLength + 1]{};
  char password_[kMissionPasswordLength + 1]{};
  uint8_t coordinate_length_ = 0;
  uint8_t password_length_ = 0;
  uint8_t selected_point_ = kNoMissionPoint;
};

}  // namespace iop
