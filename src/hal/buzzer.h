#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

class Buzzer {
 public:
  void begin();
  void setMode(BuzzerMode mode);
  void update(uint32_t now_ms);
  void setIndividual(bool buzzer1, bool buzzer2);
  bool secondAvailable() const;

 private:
  void write(bool buzzer1, bool buzzer2) const;

  BuzzerMode mode_ = BuzzerMode::Off;
};

}  // namespace iop
