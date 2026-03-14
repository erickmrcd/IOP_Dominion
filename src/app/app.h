#pragma once

#include <stdint.h>

#include "core/game_logic.h"
#include "core/scheduler.h"
#include "hal/buttons.h"
#include "hal/buzzer.h"
#include "hal/display_manager.h"
#include "hal/lora_manager.h"
#include "hal/outputs.h"
#include "hal/power_manager.h"

namespace iop {

class App {
 public:
  void begin();
  void update();

 private:
  Buttons buttons_;
  Outputs outputs_;
  Buzzer buzzer_;
  DisplayManager display_manager_;
  LoRaManager lora_manager_;
  PowerManager power_manager_;
  GameLogic game_logic_;
  Scheduler scheduler_;
};

}  // namespace iop
