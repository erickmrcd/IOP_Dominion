#include "ui/screen_remote_status.h"

#include <stdio.h>

namespace iop {

namespace {

void drawLine(U8X8& display, const uint8_t row, const RemoteNodeStatus& status) {
  char line[17] = {0};

  if (!status.online) {
    snprintf(line, sizeof(line), "R%u OFFLINE", status.node_id);
  } else if (status.self_test_active) {
    snprintf(line, sizeof(line), "R%u SELFTEST", status.node_id);
  } else {
    snprintf(line, sizeof(line), "R%u %s %03u %c", status.node_id,
             controlStateShortName(status.state), status.capture_progress_percent,
             status.degraded_mode ? '!' : ' ');
  }

  display.drawString(0, row, "                ");
  display.drawString(0, row, line);
}

}  // namespace

void renderRemoteStatusScreen(U8X8& display, const LocalNodeStatus& local_status,
                              const RemoteNodeStatus* remote_statuses, const size_t remote_count) {
  uint8_t row = 5;

  for (size_t i = 0; i < remote_count && row < 8; ++i) {
    const RemoteNodeStatus& status = remote_statuses[i];
    if (status.node_id == local_status.node_id || status.node_id == 0) {
      continue;
    }

    drawLine(display, row, status);
    ++row;
  }

  while (row < 8) {
    display.drawString(0, row, "                ");
    ++row;
  }
}

}  // namespace iop
