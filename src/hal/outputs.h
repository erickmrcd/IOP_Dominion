#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

class Outputs {
 public:
  void begin();
  void apply(const OutputFrame& frame, uint32_t now_ms);
  void setIndividual(bool group1, bool group2);

 private:
  bool blinkPhase(uint32_t now_ms) const;
  void writeGroups(bool group1, bool group2) const;
};

}  // namespace iop
