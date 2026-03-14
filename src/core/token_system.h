#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

class TokenSystem {
 public:
  void begin(LocalNodeStatus& status, uint32_t now_ms);
  void reset(LocalNodeStatus& status, uint32_t now_ms);
  bool update(uint32_t now_ms, LocalNodeStatus& status);

 private:
  uint32_t last_token_tick_ms_ = 0;
};

}  // namespace iop

