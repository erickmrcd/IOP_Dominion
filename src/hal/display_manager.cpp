#include "hal/display_manager.h"

#include "config/feature_flags.h"
#include "config/game_config.h"
#include "config/hardware_config.h"
#include "config/pinout_config.h"
#include "hal/spi_bus.h"
#include "ui/screen_boot.h"
#include "ui/screen_capture.h"
#include "ui/screen_main.h"
#include "ui/screen_mode_select.h"
#include "ui/screen_remote_status.h"
#include "ui/screen_relay.h"

namespace iop {

DisplayManager::DisplayManager()
    : display_(config::pinout::PIN_LCD_CS, config::pinout::PIN_LCD_DC,
               config::pinout::PIN_LCD_RST) {}

bool DisplayManager::begin(SpiBus& spi_bus) {
  spi_bus_ = &spi_bus;

  if (!config::flags::kEnableDisplay || !spi_bus.available()) {
    available_ = false;
    return false;
  }

  spi_bus_->prepare(SpiDevice::Display);
  display_.setBusClock(config::hardware::kDisplaySpiHz);
  display_.begin();
  display_.setPowerSave(0);
  display_.setFont(u8x8_font_chroma48medium8_r);
  display_.setContrast(config::hardware::kDisplayContrast);
  display_.setFlipMode(config::hardware::kDisplayFlipMode ? 1 : 0);
  display_.clearDisplay();
  spi_bus_->release();

  available_ = true;
  return true;
}

bool DisplayManager::available() const {
  return available_;
}

void DisplayManager::showBootBanner(const char* title, const char* line1, const char* line2) {
  if (!available_ || spi_bus_ == nullptr) {
    return;
  }

  spi_bus_->prepare(SpiDevice::Display);
  renderBootScreen(display_, title, line1, line2);
  spi_bus_->release();
}

void DisplayManager::showSelfTestStep(const char* title, const char* line1, const char* line2) {
  showBootBanner(title, line1, line2);
}

void DisplayManager::showModeSelector(const MatchConfig& match_config,
                                      const ModeSelectorState& selector_state) {
  if (!available_ || spi_bus_ == nullptr) {
    return;
  }

  spi_bus_->prepare(SpiDevice::Display);
  renderModeSelectScreen(display_, match_config, selector_state, mission_point_count_);
  spi_bus_->release();
}

void DisplayManager::showRelay(const LocalNodeStatus& status, const LocalRelay& relay,
                               const uint32_t now_ms) {
  if (!available_ || spi_bus_ == nullptr) return;
  spi_bus_->prepare(SpiDevice::Display);
  renderRelayScreen(display_, status, relay, now_ms);
  spi_bus_->release();
}

void DisplayManager::update(const LocalNodeStatus& local_status,
                            const NetworkHealthSummary& network_summary,
                            const MatchConfig& match_config,
                            const GlobalMatchState& global_match_state,
                            const RemoteNodeStatus* remote_statuses, const size_t remote_count,
                            const uint32_t now_ms, const bool force) {
  if (!available_ || spi_bus_ == nullptr) {
    return;
  }

  if (!force && last_refresh_ms_ != 0 &&
      (now_ms - last_refresh_ms_) < config::game::kDisplayRefreshMs) {
    return;
  }

  spi_bus_->prepare(SpiDevice::Display);
  display_.clearDisplay();
  renderMainScreen(display_, local_status, network_summary, match_config, global_match_state);
  renderCaptureScreen(display_, local_status, network_summary, match_config, global_match_state);
  renderRemoteStatusScreen(display_, local_status, network_summary, match_config,
                           global_match_state, remote_statuses, remote_count);
  spi_bus_->release();
  last_refresh_ms_ = now_ms;
}

void DisplayManager::showMission(const DownloadMission& mission, const MissionInput& input,
                                 const bool radio_ready, const uint32_t now_ms, const bool force) {
  if (!available_ || spi_bus_ == nullptr) return;
  if (!force && last_refresh_ms_ != 0 &&
      now_ms - last_refresh_ms_ < config::game::kDisplayRefreshMs) return;
  MissionScreen screen{};
  buildMissionScreen(mission, input, radio_ready, now_ms, screen);
  spi_bus_->prepare(SpiDevice::Display);
  for (uint8_t row = 0; row < 8; ++row) {
    display_.drawString(0, row, "                ");
    display_.drawString(0, row, screen.rows[row]);
  }
  spi_bus_->release();
  last_refresh_ms_ = now_ms;
}

}  // namespace iop
