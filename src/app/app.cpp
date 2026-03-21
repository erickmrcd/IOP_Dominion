#include "app/app.h"

#include <Arduino.h>

#include "config/app_config.h"
#include "config/feature_flags.h"
#include "config/node_config.h"

namespace iop {

void App::begin() {
  bringup_ = board_init_.begin(buttons_, status_led_, outputs_, buzzer_, spi_bus_, display_manager_,
                               lora_manager_);

  const uint32_t now_ms = millis();
  display_manager_.showBootBanner("IOP DOMINION", config::node::visibleName(), "ESP32 BRINGUP");

  self_test_requested_ = config::flags::kSelfTestAutostart || shouldEnterSelfTest(now_ms);
  self_test_finished_ = !self_test_requested_;

  if (self_test_requested_) {
    self_test_.begin(true, millis(), bringup_);
  }

  initializeRuntime(millis(), self_test_requested_);
}

void App::update() {
  const uint32_t now_ms = millis();

  if (self_test_requested_ && !self_test_finished_) {
    self_test_.update(now_ms, buttons_, status_led_, outputs_, buzzer_, display_manager_, spi_bus_,
                      lora_manager_);
    if (self_test_.completed()) {
      self_test_finished_ = true;
      initializeRuntime(now_ms, false);
    }
    return;
  }

  runNormalLoop(now_ms);
}

bool App::shouldEnterSelfTest(const uint32_t now_ms) {
  if (!config::flags::kSelfTestBootHoldEnabled) {
    return false;
  }

  buttons_.update(now_ms);
  if (!buttons_.bothPressed()) {
    return false;
  }

  const uint32_t deadline = now_ms + config::app::kSelfTestBootHoldMs;
  while (millis() < deadline) {
    const uint32_t current_ms = millis();
    buttons_.update(current_ms);
    status_led_.set(true, true);
    display_manager_.showBootBanner("SELFTEST", "HOLD BOTH", "KEEP PRESSED");
    if (!buttons_.bothPressed()) {
      status_led_.set(false, false);
      return false;
    }
    delay(20);
  }

  status_led_.set(false, false);
  return true;
}

void App::initializeRuntime(const uint32_t now_ms, const bool self_test_active) {
  scheduler_.begin(now_ms);
  buttons_.update(now_ms);
  game_logic_.begin(now_ms);
  game_logic_.setSubsystemHealth(bringup_.display_ready, bringup_.lora_ready,
                                 (!bringup_.display_ready || !bringup_.lora_ready), now_ms);
  game_logic_.setSelfTestActive(self_test_active, now_ms);

  status_led_.apply(game_logic_.buildStatusLedFrame(), now_ms);
  outputs_.apply(game_logic_.buildOutputFrame(), now_ms);
  buzzer_.setMode(game_logic_.buzzerMode());
  buzzer_.update(now_ms);

  if (display_manager_.available()) {
    display_manager_.update(game_logic_.localStatus(), game_logic_.remoteStatuses(),
                            game_logic_.remoteStatusCount(), now_ms, true);
  }
}

void App::runNormalLoop(const uint32_t now_ms) {
  if (lora_manager_.available()) {
    StatePacket packet{};
    while (lora_manager_.pollReceive(packet)) {
      game_logic_.applyIncomingPacket(packet, now_ms);
    }
  }

  const ScheduleFlags flags = scheduler_.update(now_ms);

  if (flags.input_tick) {
    buttons_.update(now_ms);
  }

  bool local_changed = false;
  if (flags.logic_tick) {
    local_changed = game_logic_.update(now_ms, buttons_.snapshot());
  }

  status_led_.apply(game_logic_.buildStatusLedFrame(), now_ms);
  outputs_.apply(game_logic_.buildOutputFrame(), now_ms);
  buzzer_.setMode(game_logic_.buzzerMode());
  buzzer_.update(now_ms);

  if (display_manager_.available() && (flags.display_tick || local_changed)) {
    display_manager_.update(game_logic_.localStatus(), game_logic_.remoteStatuses(),
                            game_logic_.remoteStatusCount(), now_ms, local_changed);
  }

  if (lora_manager_.available() && (game_logic_.needsBroadcast() || flags.heartbeat_tick)) {
    const MessageType message_type =
        game_logic_.needsBroadcast() ? MessageType::STATE_SNAPSHOT : MessageType::HEARTBEAT;
    if (lora_manager_.sendState(game_logic_.localStatus(), message_type, now_ms) &&
        message_type == MessageType::STATE_SNAPSHOT) {
      game_logic_.markBroadcastSent();
    }
  }
}

}  // namespace iop
