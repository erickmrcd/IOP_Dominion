#include "hal/outputs.h"

#include <Arduino.h>

#include "config/game_config.h"
#include "config/hardware_config.h"

namespace iop {

void Outputs::begin() {
  pinMode(config::hardware::kBlueButtonLightPin, OUTPUT);
  pinMode(config::hardware::kRedButtonLightPin, OUTPUT);
  pinMode(config::hardware::kBlueStripPin, OUTPUT);
  pinMode(config::hardware::kRedStripPin, OUTPUT);

  writePin(config::hardware::kBlueButtonLightPin, false);
  writePin(config::hardware::kRedButtonLightPin, false);
  writePin(config::hardware::kBlueStripPin, false);
  writePin(config::hardware::kRedStripPin, false);
}

void Outputs::apply(const OutputFrame& frame, const uint32_t now_ms) {
  const bool blink_on = blinkPhase(now_ms);
  const bool blue_strip = frame.blue_strip || (frame.blue_strip_blink && blink_on);
  const bool red_strip = frame.red_strip || (frame.red_strip_blink && blink_on);

  writePin(config::hardware::kBlueButtonLightPin, frame.blue_button_light);
  writePin(config::hardware::kRedButtonLightPin, frame.red_button_light);
  writePin(config::hardware::kBlueStripPin, blue_strip);
  writePin(config::hardware::kRedStripPin, red_strip);
}

bool Outputs::blinkPhase(const uint32_t now_ms) const {
  return ((now_ms / config::game::kLedBlinkIntervalMs) % 2U) == 0U;
}

void Outputs::writePin(const uint8_t pin, const bool enabled) const {
  const uint8_t level = (config::hardware::kOutputsActiveHigh == enabled) ? HIGH : LOW;
  digitalWrite(pin, level);
}

}  // namespace iop

