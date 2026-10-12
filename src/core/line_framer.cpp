#include "core/line_framer.h"

namespace iop {

bool LineFramer::push(const char c, const uint32_t now_ms) {
  last_byte_ms_ = now_ms;
  if (c == '\r') return false;
  if (c == '\n') {
    if (discarding_) { reset(); overflowed_ = true; return true; }
    buffer_[length_] = '\0';
    const bool ready = length_ > 0;
    length_ = 0;
    return ready;
  }
  if (discarding_) return false;
  if (c == '\0' || length_ == config::bluetooth::kMaxFrameBytes) {
    discarding_ = true;
    return false;
  }
  buffer_[length_++] = c;
  return false;
}

void LineFramer::reset() {
  length_ = 0;
  discarding_ = overflowed_ = false;
  buffer_[0] = '\0';
}

void LineFramer::expire(const uint32_t now_ms) {
  if ((length_ > 0 || discarding_) && now_ms - last_byte_ms_ >= config::bluetooth::kFrameTimeoutMs) {
    // No aceptar un sufijo de una linea truncada como si fuese otro comando.
    discarding_ = true;
  }
}

}  // namespace iop
