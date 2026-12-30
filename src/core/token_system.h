#pragma once

#include <stdint.h>

#include "core/types.h"
#include "core/game_parameters.h"

namespace iop {

class TokenSystem {
 public:
  void configure(const LocalGameParameters& parameters) { parameters_ = parameters; }
  void begin(LocalNodeStatus& status, uint32_t now_ms);
  void reset(LocalNodeStatus& status, uint32_t now_ms);
  void pause(uint32_t now_ms) { last_token_tick_ms_ = now_ms; }
  bool update(uint32_t now_ms, LocalNodeStatus& status, uint16_t floor = 0);

 private:
  LocalGameParameters parameters_{};
  uint32_t last_token_tick_ms_ = 0;
};

}  // namespace iop
