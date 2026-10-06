#include "app/app.h"

#include <Arduino.h>
#include <stdio.h>

#include "config/app_config.h"
#include "config/feature_flags.h"
#include "config/node_config.h"

namespace iop {

void App::begin() {
  bringup_ = board_init_.begin(buttons_, keypad_, outputs_, buzzer_, spi_bus_, display_manager_,
                               lora_manager_);

  const uint32_t now_ms = millis();
  boot_banner_since_ms_ = now_ms;
  char node_line[16];
  snprintf(node_line, sizeof(node_line), "NODE %u", config::node::current().node_id);
  display_manager_.showBootBanner("IOP DOMINION", node_line, "DISPLAY OK");

  self_test_requested_ = config::flags::kSelfTestAutostart || shouldEnterSelfTest(now_ms);
  self_test_finished_ = !self_test_requested_;

  if (self_test_requested_) {
    self_test_.begin(true, millis(), bringup_);
  }
}

void App::update() {
  const uint32_t now_ms = millis();
  if (now_ms - boot_banner_since_ms_ < config::app::kBootSplashMs) return;

  if (self_test_requested_ && !self_test_finished_) {
    self_test_.update(now_ms, buttons_, keypad_, outputs_, buzzer_, display_manager_, spi_bus_,
                      lora_manager_);
    if (self_test_.completed()) {
      self_test_finished_ = true;
      initializeRuntime(now_ms, false);
      runtime_initialized_ = true;
    }
    return;
  }

  if (!runtime_initialized_) {
    initializeRuntime(now_ms, false);
    runtime_initialized_ = true;
  }

  if (local_mode_selector_.active()) {
    runModeSelectorLoop(now_ms);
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
    display_manager_.showBootBanner("SELFTEST", "HOLD BOTH", "KEEP PRESSED");
    if (!buttons_.bothPressed()) {
      return false;
    }
    delay(20);
  }

  return true;
}

void App::initializeRuntime(const uint32_t now_ms, const bool self_test_active) {
  const bool display_ready = bringup_.display_ready && display_manager_.available();
  const bool lora_ready = bringup_.lora_ready && lora_manager_.available();

  scheduler_.begin(now_ms);
  buttons_.update(now_ms);
  game_logic_.begin(now_ms);
  game_logic_.setSubsystemHealth(display_ready, lora_ready, (!display_ready || !lora_ready), now_ms);
  game_logic_.setSelfTestActive(self_test_active, now_ms);

  buildDefaultMatchConfig(match_config_, config::node::current().node_id,
                          config::node::current().role);
  distributed_state_.begin(config::node::current().node_id, match_config_,
                           config::flags::kEnableDistributedState, lora_ready, now_ms);
  game_mode_engine_.begin(match_config_, config::node::current().node_id, now_ms);

  local_mode_selector_.begin(config::flags::kEnableLocalModeSelector);
  mode_selector_gesture_latched_ = false;
  if (config::flags::kEnableLocalModeSelector && config::flags::kLocalModeSelectorAutostart &&
      config::node::current().role != NodeRole::Organizer) {
    local_mode_selector_.open(match_config_, now_ms);
    match_config_broadcast_pending_ = false;
  } else {
    match_config_broadcast_pending_ = true;
  }

  outputs_.apply(game_logic_.buildOutputFrame(), now_ms);
  buzzer_.setMode(game_logic_.buzzerMode());
  buzzer_.update(now_ms);

  if (display_manager_.available()) {
    if (local_mode_selector_.active()) {
      display_manager_.showModeSelector(local_mode_selector_.workingConfig(),
                                        local_mode_selector_.state());
    } else {
      game_mode_engine_.update(match_config_, game_logic_.localStatus(),
                               distributed_state_.remoteStatuses(),
                               distributed_state_.remoteStatusCount(), now_ms);
      display_manager_.update(game_logic_.localStatus(), distributed_state_.networkSummary(),
                              match_config_, game_mode_engine_.state(),
                              distributed_state_.remoteStatuses(),
                              distributed_state_.remoteStatusCount(), now_ms, true);
    }
  }
}

void App::runModeSelectorLoop(const uint32_t now_ms) {
  const ScheduleFlags flags = scheduler_.update(now_ms);

  if (flags.input_tick || flags.selector_tick) {
    buttons_.update(now_ms);
  }

  if (flags.selector_tick) {
    local_mode_selector_.update(now_ms, buttons_.snapshot());
    if (display_manager_.available()) {
      display_manager_.showModeSelector(local_mode_selector_.workingConfig(),
                                        local_mode_selector_.state());
    }
  }

  MatchConfig confirmed_config{};
  if (local_mode_selector_.consumeConfirmedConfig(confirmed_config)) {
    match_config_ = confirmed_config;
    distributed_state_.setMatchConfig(match_config_);
    game_mode_engine_.setMatchConfig(match_config_, now_ms);
    game_mode_engine_.update(match_config_, game_logic_.localStatus(),
                             distributed_state_.remoteStatuses(),
                             distributed_state_.remoteStatusCount(), now_ms);
    match_config_broadcast_pending_ = true;

    if (display_manager_.available()) {
      display_manager_.update(game_logic_.localStatus(), distributed_state_.networkSummary(),
                              match_config_, game_mode_engine_.state(),
                              distributed_state_.remoteStatuses(),
                              distributed_state_.remoteStatusCount(), now_ms, true);
    }
  }
}

void App::runNormalLoop(const uint32_t now_ms) {
  const ScheduleFlags flags = scheduler_.update(now_ms);
  const bool display_ready = display_manager_.available();
  const bool lora_ready = lora_manager_.available();
  distributed_state_.setTransportHealth(lora_ready);

  bool remote_changed = false;

  if (flags.radio_poll_tick && lora_ready) {
    StatePacket packet{};
    while (lora_manager_.pollReceive(packet)) {
      remote_changed = distributed_state_.applyPacket(packet, now_ms) || remote_changed;
    }
  }

  if (flags.remote_review_tick) {
    remote_changed = distributed_state_.reviewTimeouts(now_ms) || remote_changed;
  }

  if (flags.input_tick) {
    buttons_.update(now_ms);

    const ButtonSnapshot& buttons = buttons_.snapshot();
    if (!buttons.blue_pressed || !buttons.red_pressed) {
      mode_selector_gesture_latched_ = false;
    }

    const bool selector_allowed =
        config::flags::kEnableLocalModeSelector &&
        game_logic_.localStatus().role != NodeRole::Organizer &&
        !match_config_.organizer_present &&
        game_logic_.localStatus().state == ControlState::NEUTRAL_IDLE;
    const uint32_t both_held_ms =
        (buttons.blue_held_ms < buttons.red_held_ms) ? buttons.blue_held_ms : buttons.red_held_ms;

    if (selector_allowed && !mode_selector_gesture_latched_ && buttons.blue_pressed &&
        buttons.red_pressed && both_held_ms >= config::app::kModeSelectorHoldOpenMs) {
      local_mode_selector_.open(match_config_, now_ms);
      mode_selector_gesture_latched_ = true;

      if (local_mode_selector_.active() && display_manager_.available()) {
        display_manager_.showModeSelector(local_mode_selector_.workingConfig(),
                                          local_mode_selector_.state());
      }
      return;
    }
  }

  bool local_changed = false;
  if (flags.logic_tick) {
    local_changed = game_logic_.setSubsystemHealth(display_ready, lora_ready,
                                                   (!display_ready || !lora_ready), now_ms) ||
                    local_changed;
    local_changed = game_logic_.update(now_ms, buttons_.snapshot()) || local_changed;
  }

  bool global_changed = false;
  if (flags.global_match_tick || local_changed || remote_changed) {
    global_changed = game_mode_engine_.update(match_config_, game_logic_.localStatus(),
                                              distributed_state_.remoteStatuses(),
                                              distributed_state_.remoteStatusCount(), now_ms);
    match_config_.organizer_present = game_mode_engine_.state().organizer_present;
  }

  outputs_.apply(game_logic_.buildOutputFrame(), now_ms);
  buzzer_.setMode(game_logic_.buzzerMode());
  buzzer_.update(now_ms);

  if (display_manager_.available() &&
      (flags.display_tick || local_changed || remote_changed || global_changed)) {
    display_manager_.update(game_logic_.localStatus(), distributed_state_.networkSummary(),
                            match_config_, game_mode_engine_.state(),
                            distributed_state_.remoteStatuses(),
                            distributed_state_.remoteStatusCount(), now_ms,
                            local_changed || remote_changed || global_changed);
  }

  if (config::flags::kEnableDistributedState && lora_ready &&
      (match_config_broadcast_pending_ || game_logic_.needsBroadcast() || flags.heartbeat_tick)) {
    const MessageType message_type =
        match_config_broadcast_pending_
            ? MessageType::MATCH_CONFIG_ANNOUNCE
            : (game_logic_.needsBroadcast()
                   ? distributed_state_.immediateMessageType(game_logic_.localStatus(),
                                                             game_logic_.lastEvent())
                   : distributed_state_.periodicMessageType(game_logic_.localStatus()));

    const StatePacket packet =
        distributed_state_.makePacket(game_logic_.localStatus(), match_config_, message_type, now_ms);

    if (lora_manager_.sendPacket(packet)) {
      if (match_config_broadcast_pending_) {
        match_config_broadcast_pending_ = false;
      }
      if (game_logic_.needsBroadcast() && message_type != MessageType::MATCH_CONFIG_ANNOUNCE) {
        game_logic_.markBroadcastSent();
      }
    }
  }
}

}  // namespace iop
