#include "hal/touch_input.h"

#include "config/feature_flags.h"

namespace iop {

bool TouchInput::begin() {
  head_ = 0;
  tail_ = 0;
  available_ = config::flags::kEnableTouchUi;
  return available_;
}

void TouchInput::update(const uint32_t now_ms) {
  (void)now_ms;
}

bool TouchInput::pollEvent(TouchEvent& event) {
  if (head_ == tail_) {
    return false;
  }

  event = queue_[head_];
  head_ = static_cast<uint8_t>((head_ + 1U) % kQueueCapacity);
  return true;
}

void TouchInput::pushSimulatedEvent(const TouchEvent& event) {
  const uint8_t next_tail = static_cast<uint8_t>((tail_ + 1U) % kQueueCapacity);
  if (next_tail == head_) {
    return;
  }

  queue_[tail_] = event;
  tail_ = next_tail;
}

bool TouchInput::available() const {
  return available_;
}

}  // namespace iop
