#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

class Outputs {
 public:
  void begin();
  void apply(const OutputFrame& frame, uint32_t now_ms);

 private:
  bool blinkPhase(uint32_t now_ms) const;
  void writePin(uint8_t pin, bool enabled) const;
};

}  // namespace iop

