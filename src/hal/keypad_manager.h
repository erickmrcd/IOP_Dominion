#pragma once

#include <stdint.h>

namespace iop {

enum class KeypadEventType : uint8_t { Pressed, Released };
struct KeypadEvent {
  KeypadEventType type;
  char key;
};

class KeypadManager {
 public:
  void begin();
  void update(uint32_t now_ms);
  bool popEvent(KeypadEvent& event);
  bool isPressed(char key) const;

 private:
  static constexpr uint8_t kRows = 4;
  static constexpr uint8_t kCols = 3;
  static constexpr uint8_t kQueueSize = 16;
  void enqueue(KeypadEventType type, char key);
  bool raw_[kRows][kCols]{};
  bool stable_[kRows][kCols]{};
  uint32_t changed_ms_[kRows][kCols]{};
  KeypadEvent queue_[kQueueSize]{};
  uint8_t head_ = 0;
  uint8_t tail_ = 0;
  uint8_t row_ = 0;
  uint32_t last_scan_ms_ = 0;
};

}  // namespace iop
