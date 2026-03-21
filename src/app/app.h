#pragma once

#include <stdint.h>

#include "board/board_init.h"
#include "board/self_test.h"
#include "core/game_logic.h"
#include "core/scheduler.h"
#include "hal/buttons.h"
#include "hal/buzzer.h"
#include "hal/display_manager.h"
#include "hal/lora_manager.h"
#include "hal/outputs.h"
#include "hal/spi_bus.h"
#include "hal/status_led.h"

namespace iop {

class App {
 public:
  void begin();
  void update();

 private:
  bool shouldEnterSelfTest(uint32_t now_ms);
  void initializeRuntime(uint32_t now_ms, bool self_test_active);
  void runNormalLoop(uint32_t now_ms);

  BoardInit board_init_;
  BoardBringupResult bringup_;
  SelfTest self_test_;
  SpiBus spi_bus_;
  Buttons buttons_;
  StatusLed status_led_;
  Outputs outputs_;
  Buzzer buzzer_;
  DisplayManager display_manager_;
  LoRaManager lora_manager_;
  GameLogic game_logic_;
  Scheduler scheduler_;
  bool self_test_requested_ = false;
  bool self_test_finished_ = true;
};

}  // namespace iop
