#include "ui/screen_mission.h"

#include <stdio.h>
#include <string.h>

namespace iop {
namespace {

const char* stateName(const MissionPointState state) {
  switch (state) {
    case MissionPointState::Pending: return "PEND";
    case MissionPointState::Downloading: return "DESC";
    case MissionPointState::Paused: return "PAUS";
    case MissionPointState::Complete: return "LIST";
  }
  return "----";
}

const char* noticeText(const MissionNotice notice) {
  switch (notice) {
    case MissionNotice::Paused: return "DESCARGA PAUSADA";
    case MissionNotice::Started: return "DESCARGANDO";
    case MissionNotice::Resumed: return "REANUDANDO";
    case MissionNotice::InvalidCoordinates: return "COORD INVALIDA";
    case MissionNotice::InvalidPassword: return "CLAVE INCORRECTA";
    case MissionNotice::AlreadyComplete: return "PUNTO COMPLETO";
    case MissionNotice::InputFull: return "MAXIMO DIGITOS";
    default: return "";
  }
}

}  // namespace

void buildMissionScreen(const DownloadMission& mission, const MissionInput& input,
                        const bool radio_ready, const uint32_t now_ms, MissionScreen& screen) {
  screen = MissionScreen{};
  const auto& status = mission.status();
  snprintf(screen.rows[0], 17, "%s %u/%u RF%c", mission.demoCredentials() ? "DEMO" : "DATOS",
           mission.completedCount(), status.point_count, radio_ready ? '+' : '-');
  const uint8_t pages = status.point_count == 0 ? 1 : (status.point_count + 2U) / 3U;
  const uint8_t first = static_cast<uint8_t>(((now_ms / 4000U) % pages) * 3U);
  for (uint8_t row = 0; row < 3 && first + row < status.point_count; ++row) {
    const uint8_t point = first + row;
    const uint32_t ms = mission.remainingMs(point);
    const uint32_t seconds = ms / 1000U + ((ms % 1000U) != 0 ? 1U : 0U);
    snprintf(screen.rows[row + 1], 17, "P%u %s %02lu:%02lu", point + 1U,
             stateName(status.points[point].state), static_cast<unsigned long>(seconds / 60U),
             static_cast<unsigned long>(seconds % 60U));
  }
  const bool finished_download = input.stage() == MissionInputStage::Overview &&
      status.active_point == kNoMissionPoint &&
      (input.notice() == MissionNotice::Started || input.notice() == MissionNotice::Resumed);
  snprintf(screen.rows[4], 17, "%s", !status.configured ? "CONFIG INVALIDA"
           : (mission.allComplete() ? "MISION COMPLETA"
              : (finished_download ? "PUNTO COMPLETO" : noticeText(input.notice()))));
  if (input.stage() == MissionInputStage::Coordinates) {
    const char* coordinates = input.coordinates();
    const size_t length = strlen(coordinates);
    snprintf(screen.rows[5], 17, "COORD:%s", length == 0 ? "_"
             : coordinates + (length > 10U ? length - 10U : 0U));
    snprintf(screen.rows[6], 17, "# OK * BORRAR");
  } else if (input.stage() == MissionInputStage::Password) {
    char mask[kMissionPasswordLength + 1]{};
    memset(mask, '*', input.inputLength());
    snprintf(screen.rows[5], 17, "CLAVE P%u (# OK)", input.selectedPoint() + 1U);
    snprintf(screen.rows[6], 17, "%s", input.inputLength() == 0 ? "_ (# CONFIRMAR)" : mask);
  } else {
    snprintf(screen.rows[5], 17, "%s", status.active_point == kNoMissionPoint
             ? "# INTRODUCIR" : "# OTRO * PAUSA");
    snprintf(screen.rows[6], 17, "AZ:IN RJ:PAUSA");
  }
  snprintf(screen.rows[7], 17, "AMBOS 1.5s MENU");
}

}  // namespace iop
