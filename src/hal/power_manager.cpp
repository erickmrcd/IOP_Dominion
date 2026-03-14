#include "hal/power_manager.h"

#include <Arduino.h>

#include "config/hardware_config.h"
#include "config/pinout_config.h"

namespace iop {

void PowerManager::begin() {
  pinMode(config::pinout::kDisplayCsPin, OUTPUT);
  pinMode(config::pinout::kLoRaCsPin, OUTPUT);
  pinMode(config::pinout::kDisplayResetPin, OUTPUT);
  pinMode(config::pinout::kLoRaResetPin, OUTPUT);

  digitalWrite(config::pinout::kDisplayCsPin, HIGH);
  digitalWrite(config::pinout::kLoRaCsPin, HIGH);
  digitalWrite(config::pinout::kDisplayResetPin, HIGH);
  digitalWrite(config::pinout::kLoRaResetPin, HIGH);

  pinMode(config::pinout::kBlueButtonLightPin, OUTPUT);
  pinMode(config::pinout::kRedButtonLightPin, OUTPUT);
  pinMode(config::pinout::kBlueStripPin, OUTPUT);
  pinMode(config::pinout::kRedStripPin, OUTPUT);
  pinMode(config::pinout::kBuzzerPin, OUTPUT);

  writeSafeOff(config::pinout::kBlueButtonLightPin);
  writeSafeOff(config::pinout::kRedButtonLightPin);
  writeSafeOff(config::pinout::kBlueStripPin);
  writeSafeOff(config::pinout::kRedStripPin);
  writeSafeOff(config::pinout::kBuzzerPin);
}

void PowerManager::setDisplayReady(const bool ready) {
  display_ready_ = ready;
}

void PowerManager::setLoRaReady(const bool ready) {
  lora_ready_ = ready;
}

bool PowerManager::displayReady() const {
  return display_ready_;
}

bool PowerManager::loraReady() const {
  return lora_ready_;
}

bool PowerManager::degradedMode() const {
  return !display_ready_ || !lora_ready_;
}

void PowerManager::writeSafeOff(const uint8_t pin) const {
  const uint8_t level = config::hardware::kOutputsActiveHigh ? LOW : HIGH;
  digitalWrite(pin, level);
}

}  // namespace iop
