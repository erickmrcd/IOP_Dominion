#include "hal/display_manager.h"

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#include "config/display_config.h"
#include "config/feature_flags.h"

namespace iop {

bool DisplayManager::begin(SpiBus& spi_bus) {
  (void)spi_bus;
  available_ = config::flags::kEnableDisplay && config::flags::kEnableOrganizationNodeUi;
  last_render_ms_ = 0;
  last_frame_ = UiFrame{};
  return available_;
}

bool DisplayManager::available() const {
  return available_;
}

void DisplayManager::showBootBanner(const char* title, const char* line1, const char* line2) {
  if (!available_) {
    return;
  }

  if (!config::flags::kEnableSerialLog) {
    return;
  }

  Serial.printf("[HMI:%s] %s | %s", config::display::kRendererBackendName, title, line1);
  if (line2 != nullptr) {
    Serial.printf(" | %s", line2);
  }
  Serial.println();
}

void DisplayManager::showSelfTestStep(const char* title, const char* line1, const char* line2) {
  showBootBanner(title, line1, line2);
}

bool DisplayManager::renderUi(const UiFrame& frame, const uint32_t now_ms, const bool force) {
  if (!available_) {
    return false;
  }

  if (!force && last_render_ms_ != 0U && last_render_ms_ == now_ms) {
    return false;
  }

  if (!force && memcmp(&last_frame_, &frame, sizeof(frame)) == 0) {
    return false;
  }

  last_frame_ = frame;
  last_render_ms_ = now_ms;

  if (config::flags::kEnableSerialLog && config::flags::kEnableVerboseDebug) {
    Serial.printf("[HMI] %s | %s | %s\n", frame.title, frame.subtitle, frame.footer);
  }

  return true;
}

const UiFrame& DisplayManager::lastFrame() const {
  return last_frame_;
}

}  // namespace iop
