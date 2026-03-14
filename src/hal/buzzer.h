#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

class Buzzer {
 public:
  void begin();
  void setMode(BuzzerMode mode);
  void update(uint32_t now_ms);

 private:
  void write(bool enabled) const;

  BuzzerMode mode_ = BuzzerMode::Off;
};

}  // namespace iop

