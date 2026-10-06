#include "hal/outputs.h"

#include <Arduino.h>

#include "config/game_config.h"
#include "config/hardware_config.h"
#include "config/pinout_config.h"

namespace iop {

void Outputs::begin() {
  writeGroups(false, false);
  pinMode(config::pinout::PIN_LIGHT_GROUP_1, OUTPUT);
  pinMode(config::pinout::PIN_LIGHT_GROUP_2, OUTPUT);
}

void Outputs::apply(const OutputFrame& frame, const uint32_t now_ms) {
  const bool blink_on = blinkPhase(now_ms);
  const bool blue_area = frame.blue_area_light_on || (frame.blue_area_light_blink && blink_on);
  const bool red_area = frame.red_area_light_on || (frame.red_area_light_blink && blink_on);

  // El montaje tiene dos grupos fisicos de area.
  writeGroups(blue_area, red_area);
}

void Outputs::setIndividual(const bool group1, const bool group2) {
  writeGroups(group1, group2);
}

bool Outputs::blinkPhase(const uint32_t now_ms) const {
  return ((now_ms / config::game::kAuxOutputBlinkIntervalMs) % 2U) == 0U;
}

void Outputs::writeGroups(const bool group1, const bool group2) const {
  digitalWrite(config::pinout::PIN_LIGHT_GROUP_1,
               config::hardware::outputLevel(group1, config::hardware::kLightGroup1Polarity));
  digitalWrite(config::pinout::PIN_LIGHT_GROUP_2,
               config::hardware::outputLevel(group2, config::hardware::kLightGroup2Polarity));
}

}  // namespace iop
