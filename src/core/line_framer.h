#pragma once

#include <stddef.h>
#include <stdint.h>

#include "config/bluetooth_config.h"

namespace iop {

// Un frame NDJSON. Una linea demasiado larga se descarta entera hasta LF.
class LineFramer {
 public:
  bool push(char c, uint32_t now_ms);
  void reset();
  void expire(uint32_t now_ms);
  char* data() { return buffer_; }
  bool overflowed() const { return overflowed_; }
 private:
  char buffer_[config::bluetooth::kMaxFrameBytes + 1]{};
  size_t length_ = 0;
  bool discarding_ = false;
  bool overflowed_ = false;
  uint32_t last_byte_ms_ = 0;
};

}  // namespace iop
