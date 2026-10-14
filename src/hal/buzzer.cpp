#include "hal/buzzer.h"

#include <Arduino.h>

#include "config/game_config.h"
#include "config/hardware_config.h"
#include "config/pinout_config.h"

namespace iop {

void Buzzer::begin() {
  write(false, false);
  pinMode(config::pinout::PIN_BUZZER_1, OUTPUT);
  if (secondAvailable()) pinMode(config::pinout::PIN_BUZZER_2, OUTPUT);
}

void Buzzer::setMode(const BuzzerMode mode) {
  mode_ = mode;
}

void Buzzer::update(const uint32_t now_ms) {
  switch (mode_) {
    case BuzzerMode::Off:
      write(false, false);
      break;

    case BuzzerMode::Constant:
      write(true, true);
      break;

    case BuzzerMode::Pulse:
      write(((now_ms / config::game::kBuzzerPulseIntervalMs) % 2U) == 0U,
            ((now_ms / config::game::kBuzzerPulseIntervalMs) % 2U) == 0U);
      break;
  }
}

void Buzzer::setIndividual(const bool buzzer1, const bool buzzer2) {
  write(buzzer1, buzzer2);
}

bool Buzzer::secondAvailable() const {
  return config::pinout::PIN_BUZZER_2 != config::pinout::PIN_UNUSED;
}

void Buzzer::write(const bool buzzer1, const bool buzzer2) const {
  digitalWrite(config::pinout::PIN_BUZZER_1,
               config::hardware::outputLevel(buzzer1, config::hardware::kBuzzer1Polarity));
  if (secondAvailable()) {
    digitalWrite(config::pinout::PIN_BUZZER_2,
                 config::hardware::outputLevel(buzzer2, config::hardware::kBuzzer2Polarity));
  }
}

}  // namespace iop
