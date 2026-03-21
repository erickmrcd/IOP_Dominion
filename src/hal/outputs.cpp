#include "hal/outputs.h"

#include <Arduino.h>

#include "config/game_config.h"
#include "config/hardware_config.h"
#include "config/pinout_config.h"

namespace iop {

void Outputs::begin() {
  pinMode(config::pinout::kOutputReservedBlueButtonPin, OUTPUT);
  pinMode(config::pinout::kOutputReservedRedButtonPin, OUTPUT);
  pinMode(config::pinout::kOutputReservedBlueAreaPin, OUTPUT);
  pinMode(config::pinout::kOutputReservedRedAreaPin, OUTPUT);

  writePin(config::pinout::kOutputReservedBlueButtonPin, false);
  writePin(config::pinout::kOutputReservedRedButtonPin, false);
  writePin(config::pinout::kOutputReservedBlueAreaPin, false);
  writePin(config::pinout::kOutputReservedRedAreaPin, false);
}

void Outputs::apply(const OutputFrame& frame, const uint32_t now_ms) {
  const bool blink_on = blinkPhase(now_ms);
  const bool blue_button =
      frame.blue_button_light_on || (frame.blue_button_light_blink && blink_on);
  const bool red_button = frame.red_button_light_on || (frame.red_button_light_blink && blink_on);
  const bool blue_area = frame.blue_area_light_on || (frame.blue_area_light_blink && blink_on);
  const bool red_area = frame.red_area_light_on || (frame.red_area_light_blink && blink_on);

  writePin(config::pinout::kOutputReservedBlueButtonPin, blue_button);
  writePin(config::pinout::kOutputReservedRedButtonPin, red_button);
  writePin(config::pinout::kOutputReservedBlueAreaPin, blue_area);
  writePin(config::pinout::kOutputReservedRedAreaPin, red_area);
}

bool Outputs::blinkPhase(const uint32_t now_ms) const {
  return ((now_ms / config::game::kAuxOutputBlinkIntervalMs) % 2U) == 0U;
}

void Outputs::writePin(const uint8_t pin, const bool enabled) const {
  const uint8_t level = (config::hardware::kOutputsActiveHigh == enabled) ? HIGH : LOW;
  digitalWrite(pin, level);
}

}  // namespace iop
