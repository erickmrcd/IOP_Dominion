#include "ui/screen_relay.h"

#include <cstdio>

namespace iop {
namespace {
const char* teamLabel(const Team team) {
  if (team == Team::Blue) return "AZUL";
  if (team == Team::Red) return "ROJO";
  return "NEUTRAL";
}
}

void renderRelayScreen(U8X8& display, const LocalNodeStatus& status, const LocalRelay& relay,
                       const uint32_t now_ms) {
  char rows[8][17]{};
  snprintf(rows[0], sizeof(rows[0]), "N%u CONQUISTA", status.node_id);
  snprintf(rows[1], sizeof(rows[1]), "DUENO %s", teamLabel(status.owner));
  snprintf(rows[2], sizeof(rows[2]), "AZ %03u  RJ %03u",
           relay.team(Team::Blue).points, relay.team(Team::Red).points);
  const uint8_t required = relay.required(status.owner);
  const auto& team = relay.team(status.owner);
  const auto signal = relay.signal(now_ms);
  using Page = LocalRelay::Page;
  using Signal = LocalRelay::Signal;

  if (relay.storageError()) {
    snprintf(rows[3], sizeof(rows[3]), "ERROR GUARDADO");
    snprintf(rows[4], sizeof(rows[4]), "PROGRESO PAUSADO");
  } else if (!relay.ready()) {
    snprintf(rows[3], sizeof(rows[3]), "FALTA PARTIDA");
    snprintf(rows[4], sizeof(rows[4]), "CONFIG. ARBITRO");
  } else if (relay.page() == Page::Menu) {
    snprintf(rows[3], sizeof(rows[3]), "1 VER CODIGOS");
    if (required && !relay.cooldown(now_ms))
      snprintf(rows[4], sizeof(rows[4]), "2 INTRODUCIR R%u", required);
    snprintf(rows[7], sizeof(rows[7]), "* SALIR");
  } else if (relay.page() == Page::ShowCode) {
    const auto available = relay.available(status.owner);
    snprintf(rows[3], sizeof(rows[3]), "ELIGE 1-%u", available);
    if (relay.selectedRelay()) {
      if (relay.shownCode() <= 99999999UL)
        snprintf(rows[4], sizeof(rows[4]), "R%u: %08lu", relay.selectedRelay(),
                 static_cast<unsigned long>(relay.shownCode()));
      else snprintf(rows[4], sizeof(rows[4]), "ERROR DE CODIGO");
      snprintf(rows[5], sizeof(rows[5]), "LLEVA A N%u", status.node_id == 1 ? 2 : 1);
    }
    snprintf(rows[7], sizeof(rows[7]), "* SALIR");
  } else if (relay.page() == Page::EnterCode) {
    snprintf(rows[3], sizeof(rows[3]), "RELEVO %u N%u", required, status.node_id == 1 ? 2 : 1);
    snprintf(rows[4], sizeof(rows[4]), "CODIGO ________");
    uint32_t entry = relay.entry();
    for (uint8_t i = relay.digits(); i > 0; --i) {
      rows[4][6 + i] = '0' + entry % 10;
      entry /= 10;
    }
    if (relay.cooldown(now_ms)) snprintf(rows[5], sizeof(rows[5]), "ESPERA 30 S");
    else if (signal == Signal::Wrong) snprintf(rows[5], sizeof(rows[5]), "CODIGO INVALIDO");
    snprintf(rows[7], sizeof(rows[7]), "# OK  * BORRAR");
  } else if (relay.winner() != Team::None) {
    snprintf(rows[3], sizeof(rows[3]), "VICTORIA %s", teamLabel(relay.winner()));
    snprintf(rows[4], sizeof(rows[4]), "PARTIDA CERRADA");
    snprintf(rows[7], sizeof(rows[7]), "0 CODIGOS");
  } else if (isProgressState(status.state)) {
    snprintf(rows[3], sizeof(rows[3]), "%s %s",
             status.owner == Team::None ? "CAPT" : "NEUT", teamLabel(status.active_team));
    snprintf(rows[4], sizeof(rows[4]), "PROGRESO %u%%", status.capture_progress_percent);
  } else if (isOwnedState(status.state)) {
    if (team.points == 0) snprintf(rows[3], sizeof(rows[3]), "CONQUISTA LOCAL");
    else snprintf(rows[3], sizeof(rows[3]), "TRAMO %u/%u", team.unlocked + 1U, kConquestRelays);
    if (required) snprintf(rows[4], sizeof(rows[4]), "RELEVO %u FALTA", required);
    if (signal == Signal::Unlocked) snprintf(rows[5], sizeof(rows[5]), "RELEVO VALIDADO");
    else if (required) snprintf(rows[5], sizeof(rows[5]), "BUSCA EL CODIGO");
    snprintf(rows[7], sizeof(rows[7]), "0 CODIGOS");
  } else if (status.state == ControlState::SIGNALING_CAPTURE_COMPLETE) {
    snprintf(rows[3], sizeof(rows[3]), "CAPTURA HECHA");
  }
  for (uint8_t row = 0; row < 8; ++row) {
    display.drawString(0, row, "                ");
    display.drawString(0, row, rows[row]);
  }
}

}  // namespace iop
