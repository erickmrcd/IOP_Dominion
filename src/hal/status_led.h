#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

class StatusLed {
 public:
  void begin();
  void apply(const StatusLedFrame& frame, uint32_t now_ms);
  void set(bool blue_on, bool red_on);

 private:
  bool blinkPhase(uint32_t now_ms) const;
};

}  // namespace iop
