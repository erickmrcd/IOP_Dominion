#pragma once

#include <stddef.h>
#include <stdint.h>

#include <U8x8lib.h>

#include "config/hardware_config.h"
#include "core/local_mode_selector.h"
#include "core/types.h"

namespace iop {

class SpiBus;

#if IOP_DISPLAY_PROFILE == 1
using DisplayDriver = U8X8_ST7565_ERC12864_4W_HW_SPI;
#elif IOP_DISPLAY_PROFILE == 2
using DisplayDriver = U8X8_ST7565_64128N_4W_HW_SPI;
#elif IOP_DISPLAY_PROFILE == 3
using DisplayDriver = U8X8_ST7565_JLX12864_4W_HW_SPI;
#else
#error Unsupported display profile. Adjust feature flags for the final LCD12864-06D module.
#endif

class DisplayManager {
 public:
  DisplayManager();

  bool begin(SpiBus& spi_bus);
  bool available() const;
  void showBootBanner(const char* title, const char* line1, const char* line2 = nullptr);
  void showSelfTestStep(const char* title, const char* line1, const char* line2);
  void showModeSelector(const MatchConfig& match_config, const ModeSelectorState& selector_state);
  void update(const LocalNodeStatus& local_status, const NetworkHealthSummary& network_summary,
              const MatchConfig& match_config, const GlobalMatchState& global_match_state,
              const RemoteNodeStatus* remote_statuses, size_t remote_count, uint32_t now_ms,
              bool force = false);

 private:
  DisplayDriver display_;
  SpiBus* spi_bus_ = nullptr;
  bool available_ = false;
  uint32_t last_refresh_ms_ = 0;
};

}  // namespace iop
