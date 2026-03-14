#include "ui/screen_main.h"

#include <Arduino.h>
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

void buildBar(char* output, const uint8_t width, const uint8_t percent) {
  const uint8_t filled = static_cast<uint8_t>((percent * width) / 100U);
  for (uint8_t i = 0; i < width; ++i) {
    output[i] = i < filled ? '#' : '.';
  }
  output[width] = '\0';
}

}  // namespace

void renderMainScreen(LiquidCrystal_I2C& display, const LocalNodeStatus& status) {
  char blue_bar[6] = {0};
  char red_bar[6] = {0};
  char line0[17] = {0};
  char line1[17] = {0};

  uint8_t blue_percent = 0;
  uint8_t red_percent = 0;

  switch (status.state) {
    case ControlState::BLUE_CAPTURING:
    case ControlState::BLUE_NEUTRALIZING:
      blue_percent = status.capture_progress_percent;
      break;

    case ControlState::RED_CAPTURING:
    case ControlState::RED_NEUTRALIZING:
      red_percent = status.capture_progress_percent;
      break;

    case ControlState::BLUE_OWNED:
      blue_percent = 100;
      break;

    case ControlState::RED_OWNED:
      red_percent = 100;
      break;

    case ControlState::NEUTRAL_IDLE:
      break;
  }

  buildBar(blue_bar, 5, blue_percent);
  buildBar(red_bar, 5, red_percent);
  snprintf(line0, sizeof(line0), "B%sR%s", blue_bar, red_bar);

  switch (status.state) {
    case ControlState::NEUTRAL_IDLE:
      snprintf(line1, sizeof(line1), "Neutral T:%03u", status.token_count);
      break;

    case ControlState::BLUE_CAPTURING:
      snprintf(line1, sizeof(line1), "Conq AZ %3u%%", status.capture_progress_percent);
      break;

    case ControlState::RED_CAPTURING:
      snprintf(line1, sizeof(line1), "Conq RO %3u%%", status.capture_progress_percent);
      break;

    case ControlState::BLUE_NEUTRALIZING:
      snprintf(line1, sizeof(line1), "Neut AZ %3u%%", status.capture_progress_percent);
      break;

    case ControlState::RED_NEUTRALIZING:
      snprintf(line1, sizeof(line1), "Neut RO %3u%%", status.capture_progress_percent);
      break;

    case ControlState::BLUE_OWNED:
    case ControlState::RED_OWNED:
      snprintf(line1, sizeof(line1), "%s T:%03u", teamLongName(status.owner), status.token_count);
      break;
  }

  printLine(display, 0, line0);
  printLine(display, 1, line1);
}

}  // namespace iop

