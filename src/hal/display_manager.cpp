#include "hal/display_manager.h"

#include "config/hardware_config.h"
#include "core/constants.h"
#include "ui/screen_main.h"
#include "ui/screen_remote_status.h"

namespace iop {

DisplayManager::DisplayManager()
    : primary_display_(config::hardware::kPrimaryDisplayAddress, constants::kDisplayCols,
                       constants::kDisplayRows),
      secondary_display_(config::hardware::kSecondaryDisplayAddress, constants::kDisplayCols,
                         constants::kDisplayRows) {}

void DisplayManager::begin() {
  primary_display_.init();
  primary_display_.backlight();
  primary_display_.clear();

  secondary_display_.init();
  secondary_display_.backlight();
  secondary_display_.clear();
}

void DisplayManager::update(const LocalNodeStatus& local_status,
                            const RemoteNodeStatus* remote_statuses, const size_t remote_count,
                            const uint32_t now_ms) {
  if (last_refresh_ms_ != 0 &&
      (now_ms - last_refresh_ms_) < constants::kDisplayRefreshMs) {
    return;
  }

  renderMainScreen(primary_display_, local_status);
  renderRemoteStatusScreen(secondary_display_, remote_statuses, remote_count,
                           local_status.node_id);

  last_refresh_ms_ = now_ms;
}

}  // namespace iop
