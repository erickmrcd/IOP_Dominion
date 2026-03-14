#include "ui/screen_status.h"

#include "core/constants.h"

namespace iop {
namespace {

void clearRow(U8X8& display, const uint8_t row) {
  display.drawString(0, row, "                ");
}

void drawRemoteLine(U8X8& display, const uint8_t row, const RemoteNodeStatus& status) {
  clearRow(display, row);
  display.setCursor(0, row);
  display.print(F("R"));
  display.print(status.node_id);
  display.print(F(" "));

  if (!status.online) {
    display.print(F("OFF T:---"));
    return;
  }

  display.print(teamShortName(status.owner));
  display.print(F(" P:"));
  if (status.capture_progress_percent < 100) {
    display.print(F("0"));
  }
  if (status.capture_progress_percent < 10) {
    display.print(F("0"));
  }
  display.print(status.capture_progress_percent);
  display.print(F(" T:"));
  if (status.token_count < 100) {
    display.print(F("0"));
  }
  if (status.token_count < 10) {
    display.print(F("0"));
  }
  display.print(status.token_count);
  if (status.degraded_mode) {
    display.print(F("!"));
  }
}

}  // namespace

void renderStatusScreen(U8X8& display, const LocalNodeStatus& local_status,
                        const RemoteNodeStatus* remote_statuses, const size_t remote_count) {
  uint8_t line = 4;
  for (size_t i = 0; i < remote_count && line < 7; ++i) {
    const RemoteNodeStatus& status = remote_statuses[i];
    if (status.node_id == local_status.node_id || status.node_id == 0) {
      continue;
    }

    drawRemoteLine(display, line, status);
    ++line;
  }

  while (line < 7) {
    clearRow(display, line);
    ++line;
  }

  clearRow(display, 7);
  display.setCursor(0, 7);
  display.print(F("DG:"));
  display.print(local_status.degraded_mode ? 1 : 0);
  display.print(F(" L:"));
  display.print(local_status.lora_ready ? 1 : 0);
  display.print(F(" D:"));
  display.print(local_status.display_ready ? 1 : 0);
}

}  // namespace iop
