#pragma once

#include <stddef.h>
#include <stdint.h>

#include <U8x8lib.h>

#include "core/types.h"

namespace iop {

class DisplayManager {
 public:
  DisplayManager();

  bool begin();
  void update(const LocalNodeStatus& local_status, const RemoteNodeStatus* remote_statuses,
              size_t remote_count, uint32_t now_ms, bool force = false);
  bool available() const;

 private:
#if defined(IOP_DISPLAY_PROFILE_ST7565_64128N)
  U8X8_ST7565_64128N_4W_HW_SPI display_;
#else
#error Unsupported display profile. Adjust display_manager.h for the real LCD12864-06D profile.
#endif
  bool available_ = false;
  uint32_t last_refresh_ms_ = 0;
};

}  // namespace iop
