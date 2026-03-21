#include "hal/buttons.h"

#include <Arduino.h>

#include "config/game_config.h"
#include "config/hardware_config.h"
#include "config/pinout_config.h"

namespace iop {

void Buttons::begin() {
  configureInput(blue_, config::pinout::kBlueButtonPin);
  configureInput(red_, config::pinout::kRedButtonPin);
}

void Buttons::update(const uint32_t now_ms) {
  snapshot_.blue_edge_pressed = false;
  snapshot_.blue_edge_released = false;
  snapshot_.red_edge_pressed = false;
  snapshot_.red_edge_released = false;

  updateInput(blue_, now_ms, snapshot_.blue_edge_pressed, snapshot_.blue_edge_released,
              snapshot_.blue_held_ms);
  updateInput(red_, now_ms, snapshot_.red_edge_pressed, snapshot_.red_edge_released,
              snapshot_.red_held_ms);

  snapshot_.blue_pressed = blue_.stable_state;
  snapshot_.red_pressed = red_.stable_state;
}

const ButtonSnapshot& Buttons::snapshot() const {
  return snapshot_;
}

bool Buttons::bothPressed() const {
  return snapshot_.blue_pressed && snapshot_.red_pressed;
}

void Buttons::configureInput(DebouncedInput& input, const uint8_t pin) {
  input.pin = pin;
  pinMode(pin, config::hardware::kInputsUsePullups ? INPUT_PULLUP : INPUT);
  input.raw_state = readPressed(pin);
  input.stable_state = input.raw_state;
  input.pressed_since_ms = input.stable_state ? millis() : 0;
}

void Buttons::updateInput(DebouncedInput& input, const uint32_t now_ms, bool& edge_pressed,
                          bool& edge_released, uint32_t& held_ms) {
  const bool current_raw = readPressed(input.pin);
  if (current_raw != input.raw_state) {
    input.raw_state = current_raw;
    input.last_bounce_ms = now_ms;
  }

  if ((now_ms - input.last_bounce_ms) >= config::game::kButtonDebounceMs &&
      input.stable_state != input.raw_state) {
    const bool previous = input.stable_state;
    input.stable_state = input.raw_state;

    if (input.stable_state) {
      input.pressed_since_ms = now_ms;
    }

    edge_pressed = !previous && input.stable_state;
    edge_released = previous && !input.stable_state;
  }

  held_ms = input.stable_state ? (now_ms - input.pressed_since_ms) : 0;
}

bool Buttons::readPressed(const uint8_t pin) const {
  const bool raw_high = digitalRead(pin) == HIGH;
  return config::hardware::kInputsActiveLow ? !raw_high : raw_high;
}

}  // namespace iop
