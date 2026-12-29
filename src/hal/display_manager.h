#pragma once

#include <stddef.h>
#include <stdint.h>

#include <U8x8lib.h>

#include "config/hardware_config.h"
#include "core/local_mode_selector.h"
#include "core/local_relay.h"
#include "core/types.h"
#include "ui/screen_mission.h"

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
  void setMissionPointCount(uint8_t count) { mission_point_count_ = count; }
  void showBootBanner(const char* title, const char* line1, const char* line2 = nullptr);
  void showSelfTestStep(const char* title, const char* line1, const char* line2);
  void showModeSelector(const MatchConfig& match_config, const ModeSelectorState& selector_state);
  void showRelay(const LocalNodeStatus& status, const LocalRelay& relay, uint32_t now_ms);
  void showMission(const DownloadMission& mission, const MissionInput& input,
                   bool radio_ready, uint32_t now_ms, bool force = false);
  void update(const LocalNodeStatus& local_status, const NetworkHealthSummary& network_summary,
              const MatchConfig& match_config, const GlobalMatchState& global_match_state,
              const RemoteNodeStatus* remote_statuses, size_t remote_count, uint32_t now_ms,
              bool force = false);

 private:
  DisplayDriver display_;
  SpiBus* spi_bus_ = nullptr;
  bool available_ = false;
  uint32_t last_refresh_ms_ = 0;
  uint8_t mission_point_count_ = 0;
};

}  // namespace iop
