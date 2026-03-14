#include "ui/screen_main.h"

#include "core/constants.h"

namespace iop {
namespace {

void clearRow(U8X8& display, const uint8_t row) {
  display.drawString(0, row, "                ");
}

uint8_t displayedProgress(const LocalNodeStatus& status) {
  if (status.state == ControlState::CAPTURE_COMPLETE_SIGNAL || isOwnedState(status.state)) {
    return 100;
  }

  if (isProgressState(status.state)) {
    return status.capture_progress_percent;
  }

  return 0;
}

void buildBar(char* output, const uint8_t percent) {
  const uint8_t filled =
      static_cast<uint8_t>((percent * constants::kProgressBarWidth) / 100U);
  for (uint8_t i = 0; i < constants::kProgressBarWidth; ++i) {
    output[i] = i < filled ? '#' : '.';
  }
  output[constants::kProgressBarWidth] = '\0';
}

}  // namespace

void renderMainScreen(U8X8& display, const LocalNodeStatus& status) {
  const uint8_t progress = displayedProgress(status);
  char bar[constants::kProgressBarWidth + 1] = {0};
  buildBar(bar, progress);

  for (uint8_t row = 0; row < 4; ++row) {
    clearRow(display, row);
  }

  display.setCursor(0, 0);
  display.print(F("N"));
  display.print(status.node_id);
  display.print(F(" "));
  display.print(controlStateShortName(status.state));
  display.print(status.degraded_mode ? F(" DG") : F(" OK"));

  display.setCursor(0, 1);
  display.print(F("OWN:"));
  display.print(teamShortName(status.owner));
  display.print(F(" ACT:"));
  display.print(teamShortName(status.active_team));

  display.setCursor(0, 2);
  display.print(F("PRG:"));
  if (progress < 100) {
    display.print(F("0"));
  }
  if (progress < 10) {
    display.print(F("0"));
  }
  display.print(progress);
  display.print(F(" T:"));
  if (status.token_count < 100) {
    display.print(F("0"));
  }
  if (status.token_count < 10) {
    display.print(F("0"));
  }
  display.print(status.token_count);

  display.drawString(0, 3, bar);
}

}  // namespace iop
