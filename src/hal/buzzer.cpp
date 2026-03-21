#include "hal/buzzer.h"

#include <Arduino.h>

#include "config/game_config.h"
#include "config/hardware_config.h"
#include "config/pinout_config.h"

namespace iop {

void Buzzer::begin() {
  pinMode(config::pinout::kOutputBuzzerPin, OUTPUT);
  write(false);
}

void Buzzer::setMode(const BuzzerMode mode) {
  mode_ = mode;
}

void Buzzer::update(const uint32_t now_ms) {
  switch (mode_) {
    case BuzzerMode::Off:
      write(false);
      break;

    case BuzzerMode::Constant:
      write(true);
      break;

    case BuzzerMode::Pulse:
      write(((now_ms / config::game::kBuzzerPulseIntervalMs) % 2U) == 0U);
      break;
  }
}

void Buzzer::write(const bool enabled) const {
  const uint8_t level = (config::hardware::kOutputsActiveHigh == enabled) ? HIGH : LOW;
  digitalWrite(config::pinout::kOutputBuzzerPin, level);
}

}  // namespace iop
