#include "core/control_inputs.h"

namespace iop {

void ControlInputs::begin(const uint32_t now_ms, const ButtonSnapshot& physical_buttons) {
  snapshot_ = ButtonSnapshot{};
  blue_since_ms_ = red_since_ms_ = now_ms;
  // Una entrada fisica ya activa al arrancar debe soltarse antes de actuar.
  blue_button_wait_release_ = physical_buttons.blue_pressed;
  red_button_wait_release_ = physical_buttons.red_pressed;
}

void ControlInputs::update(const ButtonSnapshot& physical_buttons, const bool keypad_blue,
                           const bool keypad_red, const uint32_t now_ms) {
  if (!physical_buttons.blue_pressed) blue_button_wait_release_ = false;
  if (!physical_buttons.red_pressed) red_button_wait_release_ = false;
  const bool blue = keypad_blue ||
                    (physical_buttons.blue_pressed && !blue_button_wait_release_);
  const bool red = keypad_red ||
                   (physical_buttons.red_pressed && !red_button_wait_release_);
  updateTeam(blue, now_ms, snapshot_.blue_pressed, snapshot_.blue_edge_pressed,
             snapshot_.blue_edge_released, snapshot_.blue_held_ms, blue_since_ms_);
  updateTeam(red, now_ms, snapshot_.red_pressed, snapshot_.red_edge_pressed,
             snapshot_.red_edge_released, snapshot_.red_held_ms, red_since_ms_);
}

const ButtonSnapshot& ControlInputs::snapshot() const { return snapshot_; }

void ControlInputs::clearEdges() {
  snapshot_.blue_edge_pressed = snapshot_.blue_edge_released = false;
  snapshot_.red_edge_pressed = snapshot_.red_edge_released = false;
}

void ControlInputs::updateTeam(const bool pressed, const uint32_t now_ms,
                               bool& current_pressed, bool& edge_pressed,
                               bool& edge_released, uint32_t& held_ms,
                               uint32_t& pressed_since_ms) {
  if (pressed != current_pressed) {
    current_pressed = pressed;
    if (pressed) {
      edge_pressed = true;
      pressed_since_ms = now_ms;
    } else {
      edge_released = true;
    }
  }
  held_ms = pressed ? now_ms - pressed_since_ms : 0;
}

}  // namespace iop
