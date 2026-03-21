#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

class Buttons {
 public:
  void begin();
  void update(uint32_t now_ms);
  const ButtonSnapshot& snapshot() const;
  bool bothPressed() const;

 private:
  struct DebouncedInput {
    uint8_t pin = 0;
    bool raw_state = false;
    bool stable_state = false;
    uint32_t last_bounce_ms = 0;
    uint32_t pressed_since_ms = 0;
  };

  void configureInput(DebouncedInput& input, uint8_t pin);
  void updateInput(DebouncedInput& input, uint32_t now_ms, bool& edge_pressed,
                   bool& edge_released, uint32_t& held_ms);
  bool readPressed(uint8_t pin) const;

  DebouncedInput blue_;
  DebouncedInput red_;
  ButtonSnapshot snapshot_;
};

}  // namespace iop
