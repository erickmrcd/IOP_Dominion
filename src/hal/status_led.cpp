#include "hal/status_led.h"

#include <Arduino.h>

#include "config/game_config.h"
#include "config/hardware_config.h"
#include "config/pinout_config.h"

namespace iop {

void StatusLed::begin() {
  pinMode(config::pinout::kOutputLedBluePin, OUTPUT);
  pinMode(config::pinout::kOutputLedRedPin, OUTPUT);
  set(false, false);
}

void StatusLed::set(const bool blue_on, const bool red_on) {
  const uint8_t blue_level = (config::hardware::kOutputsActiveHigh == blue_on) ? HIGH : LOW;
  const uint8_t red_level = (config::hardware::kOutputsActiveHigh == red_on) ? HIGH : LOW;
  digitalWrite(config::pinout::kOutputLedBluePin, blue_level);
  digitalWrite(config::pinout::kOutputLedRedPin, red_level);
}

void StatusLed::apply(const StatusLedFrame& frame, const uint32_t now_ms) {
  const bool blink_on = blinkPhase(now_ms);
  const bool blue_on = frame.blue_on || (frame.blue_blink && blink_on);
  const bool red_on = frame.red_on || (frame.red_blink && blink_on);
  set(blue_on, red_on);
}

bool StatusLed::blinkPhase(const uint32_t now_ms) const {
  return ((now_ms / config::game::kStatusLedBlinkIntervalMs) % 2U) == 0U;
}

}  // namespace iop
