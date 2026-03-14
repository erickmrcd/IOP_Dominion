#include "hal/display_manager.h"

#include <Arduino.h>

#include "config/game_config.h"
#include "config/hardware_config.h"
#include "config/pinout_config.h"
#include "core/constants.h"
#include "ui/screen_main.h"
#include "ui/screen_status.h"

namespace iop {

DisplayManager::DisplayManager()
    : display_(config::pinout::kDisplayCsPin, config::pinout::kDisplayDcPin,
               config::pinout::kDisplayResetPin) {}

bool DisplayManager::begin() {
  digitalWrite(config::pinout::kLoRaCsPin, HIGH);
  display_.setBusClock(config::hardware::kDisplaySpiHz);
  display_.begin();
  display_.setPowerSave(0);
  display_.setFont(u8x8_font_chroma48medium8_r);
  display_.setContrast(config::hardware::kDisplayContrast);
  display_.setFlipMode(config::hardware::kDisplayFlipMode ? 1 : 0);
  display_.clearDisplay();
  available_ = true;
  return available_;
}

void DisplayManager::update(const LocalNodeStatus& local_status,
                            const RemoteNodeStatus* remote_statuses, const size_t remote_count,
                            const uint32_t now_ms, const bool force) {
  if (!available_) {
    return;
  }

  if (!force && last_refresh_ms_ != 0 &&
      (now_ms - last_refresh_ms_) < config::game::kDisplayRefreshMs) {
    return;
  }

  digitalWrite(config::pinout::kLoRaCsPin, HIGH);
  renderMainScreen(display_, local_status);
  renderStatusScreen(display_, local_status, remote_statuses, remote_count);
  last_refresh_ms_ = now_ms;
}

bool DisplayManager::available() const {
  return available_;
}

}  // namespace iop
