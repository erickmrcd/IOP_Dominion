#pragma once

#include <stdint.h>

namespace iop {

struct LocalGameParameters {
  uint32_t capture_hold_ms = 8000;
  uint32_t neutralize_hold_ms = 8000;
  uint32_t token_duration_ms = 9000;
  uint16_t total_tokens = 100;
};

}  // namespace iop
