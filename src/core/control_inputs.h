#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

// Combina controles ya leidos por HAL y conserva flancos hasta su consumo.
class ControlInputs {
 public:
  void begin(uint32_t now_ms, const ButtonSnapshot& physical_buttons);
  void update(const ButtonSnapshot& physical_buttons, bool keypad_blue,
              bool keypad_red, uint32_t now_ms);
  const ButtonSnapshot& snapshot() const;
  void clearEdges();

 private:
  void updateTeam(bool pressed, uint32_t now_ms, bool& current_pressed,
                  bool& edge_pressed, bool& edge_released, uint32_t& held_ms,
                  uint32_t& pressed_since_ms);
  ButtonSnapshot snapshot_{};
  uint32_t blue_since_ms_ = 0;
  uint32_t red_since_ms_ = 0;
  bool blue_button_wait_release_ = false;
  bool red_button_wait_release_ = false;
};

}  // namespace iop
