#pragma once

#include <stdint.h>

#include "board/board_init.h"
#include "board/self_test.h"
#include "core/distributed_state.h"
#include "core/download_mission.h"
#include "core/control_inputs.h"
#include "core/game_logic.h"
#include "core/game_mode_engine.h"
#include "core/local_mode_selector.h"
#include "core/local_relay.h"
#include "core/match_config.h"
#include "core/scheduler.h"
#include "core/bluetooth_protocol.h"
#include "core/bluetooth_access.h"
#include "hal/bluetooth_manager.h"
#include "hal/firmware_update.h"
#include "hal/settings_storage.h"
#include "hal/buttons.h"
#include "hal/buzzer.h"
#include "hal/display_manager.h"
#include "hal/lora_manager.h"
#include "hal/keypad_manager.h"
#include "hal/outputs.h"
#include "hal/spi_bus.h"

namespace iop {

class App {
 public:
  void begin();
  void update();

 private:
  bool shouldEnterSelfTest(uint32_t now_ms);
  void initializeRuntime(uint32_t now_ms, bool self_test_active);
  void initializeMissionInput(uint32_t now_ms);
  void updateRuntimeInputs(uint32_t now_ms);
  void runModeSelectorLoop(uint32_t now_ms);
  void runNormalLoop(uint32_t now_ms);
  void runMissionLoop(uint32_t now_ms);
  void logMissionChanges(uint32_t now_ms);
  void logFieldStatus(uint32_t now_ms);
  void updateBluetooth(uint32_t now_ms);
  void resetRuntimeSession(uint32_t now_ms);
  bool updateGlobalMatch(uint32_t now_ms);
  void initializeCapture(uint32_t now_ms);
  const char* editSettingsError() const;

  BoardInit board_init_;
  BoardBringupResult bringup_;
  SelfTest self_test_;
  SpiBus spi_bus_;
  Buttons buttons_;
  KeypadManager keypad_;
  ControlInputs control_inputs_;
  Outputs outputs_;
  Buzzer buzzer_;
  DisplayManager display_manager_;
  LoRaManager lora_manager_;
  GameLogic game_logic_;
  DistributedState distributed_state_;
  GameModeEngine game_mode_engine_;
  LocalModeSelector local_mode_selector_;
  LocalRelay local_relay_;
  DownloadMission download_mission_;
  MissionInput mission_input_;
  MissionPointState logged_mission_states_[kMissionArmyCount][kMaxMissionPoints]{};
  MatchConfig match_config_;
  Scheduler scheduler_;
  BluetoothManager bluetooth_;
#if IOP_ENABLE_BLUETOOTH
  FirmwareUpdate firmware_update_;
#endif
  BluetoothAccess bluetooth_access_;
  SettingsStorage settings_storage_;
  RuntimeSettings runtime_settings_{};
  BluetoothCommand bluetooth_command_{};
  uint32_t bluetooth_session_ = 0;
  bool settings_persisted_ = false;
  bool self_test_requested_ = false;
  bool self_test_finished_ = true;
  bool match_config_broadcast_pending_ = false;
  bool mode_selector_gesture_latched_ = false;
  bool relay_keys_suppressed_ = false;
  bool runtime_initialized_ = false;
  bool identity_ready_ = true;
  uint32_t last_field_log_ms_ = 0;
  uint32_t boot_banner_since_ms_ = 0;
};

}  // namespace iop
