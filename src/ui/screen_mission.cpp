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
    case MissionNotice::ChooseArmy: return "ELIGE EJERCITO";
    case MissionNotice::Interrupted: return "RIVAL: EN PAUSA";
    default: return "";
  }
}

}  // namespace

void buildMissionScreen(const DownloadMission& mission, const MissionInput& input,
                        const bool radio_ready, const uint32_t now_ms, MissionScreen& screen) {
  screen = MissionScreen{};
  const auto& status = mission.status();
  if (status.active_point != kNoMissionPoint && input.stage() == MissionInputStage::Overview) {
    const uint8_t index = status.active_point;
    const auto& point = status.points[index];
    const uint32_t seconds = (mission.remainingMs(index) + 999U) / 1000U;
    snprintf(screen.rows[0], 17, "%s", mission.armyName(mission.army()));
    snprintf(screen.rows[1], 17, "DESCARGA DATOS");
    snprintf(screen.rows[2], 17, "%s P%u %3u%% RF%c", missionArmyCode(mission.army()),
             index + 1U, missionProgressPercent(point, status.duration_ms), radio_ready ? '+' : '-');
    if ((point.elapsed_ms / 4000U) % 2U == 0) {
      char bar[15];
      const uint8_t filled = static_cast<uint8_t>(
          static_cast<uint64_t>(point.elapsed_ms) * 14U / status.duration_ms);
      for (uint8_t cell = 0; cell < 14; ++cell) bar[cell] = cell < filled ? '=' : '.';
      bar[14] = '\0';
      snprintf(screen.rows[3], 17, "[%s]", bar);
    } else {
      snprintf(screen.rows[3], 17, "RESTA %02lu:%02lu", static_cast<unsigned long>(seconds / 60U),
               static_cast<unsigned long>(seconds % 60U));
    }
    snprintf(screen.rows[4], 17, "%s", mission.pointName(index));
    snprintf(screen.rows[5], 17, "# OTRO * PAUSA");
    snprintf(screen.rows[6], 17, "%s", mission.army() == MissionArmy::USA
             ? "ROJO CANCELA" : "AZUL CANCELA");
    snprintf(screen.rows[7], 17, "AMBOS 1.5s MENU");
    return;
  }
  snprintf(screen.rows[0], 17, "%s %s %u/%u RF%c", mission.demoCredentials() ? "DEMO" : "DATA",
           missionArmyCode(mission.army()), mission.completedCount(), status.point_count,
           radio_ready ? '+' : '-');
  const uint8_t pages = status.point_count == 0 ? 1 : (status.point_count + 2U) / 3U;
  // Cada pagina muestra ambas vistas antes de avanzar al siguiente grupo.
  const uint8_t first = static_cast<uint8_t>(((now_ms / 8000U) % pages) * 3U);
  const bool show_bar = (now_ms / 4000U) % 2U != 0;
  for (uint8_t row = 0; row < 3 && first + row < status.point_count; ++row) {
    const uint8_t point = first + row;
    const uint32_t ms = mission.remainingMs(point);
    const uint32_t seconds = ms / 1000U + ((ms % 1000U) != 0 ? 1U : 0U);
    char default_name[5];
    snprintf(default_name, sizeof(default_name), "P%u", point + 1U);
    const char* name = mission.pointName(point);
    const bool custom_name = strcmp(name, default_name) != 0;
    if (show_bar) {
      char bar[7];
      const uint8_t filled = status.duration_ms == 0 ? 0 :
          static_cast<uint8_t>(static_cast<uint64_t>(status.points[point].elapsed_ms) * 6U /
                               status.duration_ms);
      for (uint8_t cell = 0; cell < 6; ++cell) bar[cell] = cell < filled ? '=' : '.';
      bar[6] = '\0';
      if (custom_name) snprintf(screen.rows[row + 1], 17, "%.7s [%s]", name, bar);
      else snprintf(screen.rows[row + 1], 17, "%s %s [%s]", name,
                    stateName(status.points[point].state), bar);
    } else {
      if (custom_name) {
        const char state = status.points[point].state == MissionPointState::Paused ? 'H'
                           : stateName(status.points[point].state)[0];
        snprintf(screen.rows[row + 1], 17, "%.*s %c %02lu:%02lu", seconds >= 60000U ? 6 : 7, name, state,
                 static_cast<unsigned long>(seconds / 60U), static_cast<unsigned long>(seconds % 60U));
      } else snprintf(screen.rows[row + 1], 17, "%s %s %02lu:%02lu", name,
                      stateName(status.points[point].state), static_cast<unsigned long>(seconds / 60U),
                      static_cast<unsigned long>(seconds % 60U));
    }
  }
  const bool finished_download = input.stage() == MissionInputStage::Overview &&
      status.active_point == kNoMissionPoint &&
      (input.notice() == MissionNotice::Started || input.notice() == MissionNotice::Resumed);
  snprintf(screen.rows[4], 17, "%s", !status.configured ? "CONFIG INVALIDA"
           : (mission.allComplete() ? "MISION COMPLETA"
              : (finished_download ? "PUNTO COMPLETO" : noticeText(input.notice()))));
  if (input.stage() == MissionInputStage::Army) {
    snprintf(screen.rows[4], 17, "%s", input.armyChoice() == '\0' ? "ELIGE EJERCITO" :
             mission.armyName(input.armyChoice() == '1' ? MissionArmy::USA : MissionArmy::ESP));
    snprintf(screen.rows[5], 17, "1 USA / 2 ESP");
    snprintf(screen.rows[6], 17, "%s", input.armyChoice() == '1' ? "USA AZUL # OK"
             : (input.armyChoice() == '2' ? "ESP ROJO # OK" : "# OK * VOLVER"));
  } else if (input.stage() == MissionInputStage::Coordinates) {
    const char* coordinates = input.coordinates();
    const size_t length = strlen(coordinates);
    snprintf(screen.rows[5], 17, "COORD:%s", length == 0 ? "_"
             : coordinates + (length > 10U ? length - 10U : 0U));
    snprintf(screen.rows[6], 17, "# OK * BORRAR");
  } else if (input.stage() == MissionInputStage::Password) {
    char mask[kMissionPasswordLength + 1]{};
    memset(mask, '*', input.inputLength());
    if (input.notice() == MissionNotice::None) snprintf(screen.rows[4], 17, "CLAVE (# OK)");
    snprintf(screen.rows[5], 17, "%s", mission.pointName(input.selectedPoint()));
    snprintf(screen.rows[6], 17, "%s", input.inputLength() == 0 ? "_ (# CONFIRMAR)" : mask);
  } else {
    snprintf(screen.rows[5], 17, "%s", status.active_point == kNoMissionPoint
             ? "# NUEVA DESCARGA" : "# OTRO * PAUSA");
    snprintf(screen.rows[6], 17, "%s", status.active_point == kNoMissionPoint
             ? "1 USA / 2 ESP" : (mission.army() == MissionArmy::USA
                 ? "ROJO CANCELA" : "AZUL CANCELA"));
  }
  snprintf(screen.rows[7], 17, "AMBOS 1.5s MENU");
}

}  // namespace iop
