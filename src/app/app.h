#pragma once

#include <stdint.h>

#include "board/board_init.h"
#include "board/self_test.h"
#include "core/distributed_state.h"
#include "core/game_logic.h"
#include "core/game_mode_engine.h"
#include "core/local_mode_selector.h"
#include "core/match_config.h"
#include "core/scheduler.h"
#include "hal/buttons.h"
#include "hal/buzzer.h"
#include "hal/display_manager.h"
#include "hal/lora_manager.h"
#include "hal/keypad_manager.h"
#include "hal/outputs.h"
#include "hal/spi_bus.h"
#include "app/ble_application_api.h"
#include "ble/ble_manager.h"

namespace iop {

class App : public BleApplicationApi {
 public:
  void begin();
  void update();
  ble::Snapshot bleSnapshot(uint32_t now_ms) const override;
  ble::AccessContext bleAccessContext() const override;
  ble::Result applyBleConfig(const MatchConfig& match,
                            const config::node::NodeRuntimeConfig& node,
                            const char* name, uint32_t now_ms) override;
  ble::Result runBleSelfTest(uint32_t now_ms) override;
  ble::Result clearBleErrors() override;

 private:
  bool shouldEnterSelfTest(uint32_t now_ms);
  void initializeRuntime(uint32_t now_ms, bool self_test_active);
  void runModeSelectorLoop(uint32_t now_ms);
  void runNormalLoop(uint32_t now_ms);
  void refreshBleBringup();

  BoardInit board_init_;
  BoardBringupResult bringup_;
  SelfTest self_test_;
  SpiBus spi_bus_;
  Buttons buttons_;
  KeypadManager keypad_;
  Outputs outputs_;
  Buzzer buzzer_;
  DisplayManager display_manager_;
  LoRaManager lora_manager_;
  GameLogic game_logic_;
  DistributedState distributed_state_;
  GameModeEngine game_mode_engine_;
  LocalModeSelector local_mode_selector_;
  MatchConfig match_config_;
  config::node::NodeRuntimeConfig node_runtime_{};
  char node_name_[config::ble::kNameLength + 1]{};
  ble::BleManager ble_manager_;
  Scheduler scheduler_;
  bool self_test_requested_ = false;
  bool self_test_finished_ = true;
  bool match_config_broadcast_pending_ = false;
  bool mode_selector_gesture_latched_ = false;
  bool runtime_initialized_ = false;
  uint32_t boot_banner_since_ms_ = 0;
};

}  // namespace iop
