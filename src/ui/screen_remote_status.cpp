#include "ui/screen_remote_status.h"

#include <stdio.h>

#include "core/constants.h"

namespace iop {
namespace {

void printLine(LiquidCrystal_I2C& display, const uint8_t row, const char* text) {
  char padded[constants::kDisplayCols + 1] = {0};
  snprintf(padded, sizeof(padded), "%-16s", text);
  display.setCursor(0, row);
  display.print(padded);
}

void formatRemoteLine(char* output, const size_t output_size, const RemoteNodeStatus& status) {
  if (!status.online) {
    snprintf(output, output_size, "N%u OFFLINE", status.node_id);
    return;
  }

  snprintf(output, output_size, "N%u %s T:%03u", status.node_id, teamShortName(status.owner),
           status.token_count);
}

}  // namespace

void renderRemoteStatusScreen(LiquidCrystal_I2C& display, const RemoteNodeStatus* remote_statuses,
                              const size_t remote_count, const uint8_t current_node_id) {
  char line0[17] = "Sin remotos";
  char line1[17] = "Esperando...";
  uint8_t printed = 0;

  for (size_t i = 0; i < remote_count && printed < constants::kRemoteLinesPerScreen; ++i) {
    const RemoteNodeStatus& candidate = remote_statuses[i];
    if (candidate.node_id == current_node_id || candidate.node_id == 0) {
      continue;
    }

    char formatted[17] = {0};
    formatRemoteLine(formatted, sizeof(formatted), candidate);

    if (printed == 0) {
      snprintf(line0, sizeof(line0), "%s", formatted);
    } else {
      snprintf(line1, sizeof(line1), "%s", formatted);
    }
    ++printed;
  }

  printLine(display, 0, line0);
  printLine(display, 1, line1);
}

}  // namespace iop

