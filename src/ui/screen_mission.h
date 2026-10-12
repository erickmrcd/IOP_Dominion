#pragma once

#include "ui/mission_input.h"

namespace iop {

struct MissionScreen { char rows[8][17]{}; };
void buildMissionScreen(const DownloadMission& mission, const MissionInput& input,
                        bool radio_ready, uint32_t now_ms, MissionScreen& screen);

}  // namespace iop
