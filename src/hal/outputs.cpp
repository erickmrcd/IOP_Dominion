#include "hal/outputs.h"

#include <Arduino.h>

#include "config/game_config.h"
#include "config/hardware_config.h"
#include "config/pinout_config.h"

namespace iop {

void Outputs::begin() {
  pinMode(config::pinout::kBlueButtonLightPin, OUTPUT);
  pinMode(config::pinout::kRedButtonLightPin, OUTPUT);
  pinMode(config::pinout::kBlueStripPin, OUTPUT);
  pinMode(config::pinout::kRedStripPin, OUTPUT);

  writePin(config::pinout::kBlueButtonLightPin, false);
  writePin(config::pinout::kRedButtonLightPin, false);
  writePin(config::pinout::kBlueStripPin, false);
  writePin(config::pinout::kRedStripPin, false);
}

void Outputs::apply(const OutputFrame& frame, const uint32_t now_ms) {
  const bool blink_on = blinkPhase(now_ms);
  const bool blue_strip = frame.blue_strip || (frame.blue_strip_blink && blink_on);
  const bool red_strip = frame.red_strip || (frame.red_strip_blink && blink_on);

  writePin(config::pinout::kBlueButtonLightPin, frame.blue_button_light);
  writePin(config::pinout::kRedButtonLightPin, frame.red_button_light);
  writePin(config::pinout::kBlueStripPin, blue_strip);
  writePin(config::pinout::kRedStripPin, red_strip);
}

bool Outputs::blinkPhase(const uint32_t now_ms) const {
  return ((now_ms / config::game::kLedBlinkIntervalMs) % 2U) == 0U;
}

void Outputs::writePin(const uint8_t pin, const bool enabled) const {
  const uint8_t level = (config::hardware::kOutputsActiveHigh == enabled) ? HIGH : LOW;
  digitalWrite(pin, level);
}

}  // namespace iop
