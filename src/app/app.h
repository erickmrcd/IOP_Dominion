#pragma once

#include <stdint.h>

#include "board/board_init.h"
#include "core/control_session.h"
#include "core/distributed_state.h"
#include "core/game_mode_engine.h"
#include "core/global_match_state.h"
#include "core/match_config.h"
#include "core/node_registry.h"
#include "core/scheduler.h"
#include "hal/display_manager.h"
#include "hal/lora_manager.h"
#include "hal/spi_bus.h"
#include "hal/touch_input.h"
#include "ui/ui_manager.h"

namespace iop {

class App {
 public:
  void begin();
  void update();

 private:
  void initializeRuntime(uint32_t now_ms);
  void pollRadio(uint32_t now_ms, bool& remote_changed);
  void refreshModels(uint32_t now_ms);
  void processTouch(uint32_t now_ms, bool& ui_changed, bool& config_changed);
  bool applyUiAction(UiNavigationAction action, uint32_t now_ms);
  bool applyScreenEdit(UiNavigationAction action, uint32_t now_ms);
  void applyActiveConfig(uint32_t now_ms);
  void sendStateAnnouncements(uint32_t now_ms, const ScheduleFlags& flags);
  void sendPendingControlMessages(uint32_t now_ms);
  void bumpLocalStatusTick(uint32_t now_ms);

  BoardInit board_init_;
  BoardBringupResult bringup_{};
  SpiBus spi_bus_;
  DisplayManager display_manager_;
  TouchInput touch_input_;
  LoRaManager lora_manager_;
  DistributedState distributed_state_;
  GameModeEngine game_mode_engine_;
  NodeRegistry node_registry_;
  GlobalMatchStateModel global_match_state_;
  ControlSession control_session_;
  UiManager ui_manager_;
  Scheduler scheduler_;
  LocalNodeStatus local_status_{};
  bool match_config_announce_pending_ = false;
  bool boot_render_pending_ = true;
};

}  // namespace iop
