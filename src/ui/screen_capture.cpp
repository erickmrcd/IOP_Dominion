#include "ui/screen_capture.h"

#include <stdio.h>

#include "core/constants.h"

namespace iop {

namespace {

void buildBar(char* output, const uint8_t percent) {
  const uint8_t filled =
      static_cast<uint8_t>((percent * constants::kProgressBarWidth) / 100U);

  for (uint8_t i = 0; i < constants::kProgressBarWidth; ++i) {
    output[i] = (i < filled) ? '#' : '.';
  }
  output[constants::kProgressBarWidth] = '\0';
}

}  // namespace

void renderCaptureScreen(U8X8& display, const LocalNodeStatus& status) {
  char bar[constants::kProgressBarWidth + 1] = {0};
  char line4[17] = {0};
  const uint8_t progress =
      (status.state == ControlState::SIGNALING_CAPTURE_COMPLETE || isOwnedState(status.state))
          ? 100
          : status.capture_progress_percent;

  buildBar(bar, progress);

  if (status.degraded_mode) {
    snprintf(line4, sizeof(line4), "DEGRADED MODE");
  } else if (status.state == ControlState::BLUE_OWNED) {
    snprintf(line4, sizeof(line4), "BLUE CONTROLS");
  } else if (status.state == ControlState::RED_OWNED) {
    snprintf(line4, sizeof(line4), "RED CONTROLS");
  } else if (status.state == ControlState::SIGNALING_CAPTURE_COMPLETE) {
    snprintf(line4, sizeof(line4), "CAPTURE LOCKED");
  } else if (status.state == ControlState::NEUTRAL_IDLE) {
    snprintf(line4, sizeof(line4), "READY FOR HOLD");
  } else {
    snprintf(line4, sizeof(line4), "%s %03u%%", teamLongName(status.active_team), progress);
  }

  display.drawString(0, 3, bar);
  display.drawString(0, 4, "                ");
  display.drawString(0, 4, line4);
}

}  // namespace iop
