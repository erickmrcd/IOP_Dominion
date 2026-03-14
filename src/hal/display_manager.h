#pragma once

#include <stddef.h>
#include <stdint.h>

#include <LiquidCrystal_I2C.h>

#include "core/types.h"

namespace iop {

class DisplayManager {
 public:
  DisplayManager();

  void begin();
  void update(const LocalNodeStatus& local_status, const RemoteNodeStatus* remote_statuses,
              size_t remote_count, uint32_t now_ms);

 private:
  LiquidCrystal_I2C primary_display_;
  LiquidCrystal_I2C secondary_display_;
  uint32_t last_refresh_ms_ = 0;
};

}  // namespace iop

