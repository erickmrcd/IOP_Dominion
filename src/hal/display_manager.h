#pragma once

#include <stdint.h>

#include "ui/ui_manager.h"

namespace iop {

class SpiBus;

class DisplayManager {
 public:
  bool begin(SpiBus& spi_bus);
  bool available() const;
  void showBootBanner(const char* title, const char* line1, const char* line2 = nullptr);
  void showSelfTestStep(const char* title, const char* line1, const char* line2);
  bool renderUi(const UiFrame& frame, uint32_t now_ms, bool force = false);

  const UiFrame& lastFrame() const;

 private:
  UiFrame last_frame_{};
  bool available_ = false;
  uint32_t last_render_ms_ = 0;
};

}  // namespace iop
