#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

class TouchInput {
 public:
  bool begin();
  void update(uint32_t now_ms);
  bool pollEvent(TouchEvent& event);
  void pushSimulatedEvent(const TouchEvent& event);
  bool available() const;

 private:
  static constexpr uint8_t kQueueCapacity = 6;

  TouchEvent queue_[kQueueCapacity]{};
  uint8_t head_ = 0;
  uint8_t tail_ = 0;
  bool available_ = false;
};

}  // namespace iop
