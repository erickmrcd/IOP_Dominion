#include "app/app.h"

#include <Arduino.h>

#include "config/feature_flags.h"
#include "config/node_config.h"

namespace iop {

namespace {

GameModeType cycleGameMode(const GameModeType current, const int8_t delta) {
  static constexpr GameModeType kModes[] = {GameModeType::DOMINATION_SIMPLE,
                                            GameModeType::CONQUEST_SUPERIORITY,
                                            GameModeType::KING_OF_THE_HILL,
                                            GameModeType::RUSH_OR_SECTOR};
  int8_t current_index = 0;
  for (int8_t i = 0; i < static_cast<int8_t>(sizeof(kModes) / sizeof(kModes[0])); ++i) {
    if (kModes[i] == current) {
      current_index = i;
      break;
    }
  }

  int8_t next_index = static_cast<int8_t>(current_index + delta);
  if (next_index < 0) {
    next_index = 0;
  }
  if (next_index >= static_cast<int8_t>(sizeof(kModes) / sizeof(kModes[0]))) {
    next_index = static_cast<int8_t>((sizeof(kModes) / sizeof(kModes[0])) - 1U);
  }
  return kModes[next_index];
}

}  // namespace

void App::begin() {
  bringup_ = board_init_.begin(spi_bus_, display_manager_, touch_input_, lora_manager_);

  const uint32_t now_ms = millis();
  display_manager_.showBootBanner("IOP ORGANIZER", config::node::visibleName(),
                                  config::node::boardLabel());
  initializeRuntime(now_ms);
}

void App::update() {
  const uint32_t now_ms = millis();
  const ScheduleFlags flags = scheduler_.update(now_ms);

  bool remote_changed = false;
  bool ui_changed = false;
  bool config_changed = false;

  distributed_state_.setTransportHealth(lora_manager_.available());

  if (flags.radio_poll_tick) {
    pollRadio(now_ms, remote_changed);
  }

  if (flags.remote_review_tick) {
    remote_changed = distributed_state_.reviewTimeouts(now_ms) || remote_changed;
  }

  if (flags.input_tick) {
    touch_input_.update(now_ms);
    processTouch(now_ms, ui_changed, config_changed);
  }

  if (flags.global_match_tick || remote_changed || config_changed || boot_render_pending_) {
    refreshModels(now_ms);
    ui_changed = true;
  }

  const UiDataModel ui_data_model{&control_session_.snapshot(),
                                  node_registry_.entries(),
                                  node_registry_.entryCount(),
                                  &node_registry_.summary(),
                                  &global_match_state_.state(),
                                  &distributed_state_.networkSummary(),
                                  &local_status_};

  if (ui_manager_.update(ui_data_model, now_ms) ||
      boot_render_pending_) {
    display_manager_.renderUi(ui_manager_.frame(), now_ms, boot_render_pending_);
    boot_render_pending_ = false;
  } else if (ui_changed) {
    display_manager_.renderUi(ui_manager_.frame(), now_ms, true);
  }

  sendStateAnnouncements(now_ms, flags);
  sendPendingControlMessages(now_ms);
}

void App::initializeRuntime(const uint32_t now_ms) {
  scheduler_.begin(now_ms);

  local_status_ = LocalNodeStatus{};
  local_status_.node_id = config::node::current().node_id;
  local_status_.role = config::node::current().role;
  local_status_.state = ControlState::NEUTRAL_IDLE;
  local_status_.owner = Team::None;
  local_status_.active_team = Team::None;
  local_status_.capture_progress_percent = 0;
  local_status_.token_count = 0;
  local_status_.state_since_ms = now_ms;
  local_status_.last_update_ms = now_ms;
  local_status_.logical_tick = 1;
  local_status_.display_ready = bringup_.display_ready;
  local_status_.lora_ready = bringup_.lora_ready;
  local_status_.degraded_mode = !bringup_.lora_ready;
  local_status_.self_test_active = false;

  MatchConfig initial_config{};
  buildDefaultMatchConfig(initial_config, local_status_.node_id, local_status_.role);
  initial_config.organizer_present = true;

  control_session_.begin(local_status_.node_id, local_status_.role, initial_config, now_ms);
  distributed_state_.begin(local_status_.node_id, control_session_.activeConfig(),
                           config::flags::kEnableDistributedState, local_status_.lora_ready, now_ms);
  game_mode_engine_.begin(control_session_.activeConfig(), local_status_.node_id, now_ms);
  node_registry_.begin(local_status_.node_id, local_status_.role);
  global_match_state_.begin();
  ui_manager_.begin();
  refreshModels(now_ms);
  match_config_announce_pending_ = true;
}

void App::pollRadio(const uint32_t now_ms, bool& remote_changed) {
  if (!lora_manager_.available()) {
    distributed_state_.setTransportHealth(false);
    return;
  }

  distributed_state_.setTransportHealth(true);
  StatePacket packet{};
  while (lora_manager_.pollReceive(packet)) {
    remote_changed = distributed_state_.applyPacket(packet, now_ms) || remote_changed;
  }
}

void App::refreshModels(const uint32_t now_ms) {
  game_mode_engine_.update(control_session_.activeConfig(), local_status_,
                           distributed_state_.remoteStatuses(),
                           distributed_state_.remoteStatusCount(), now_ms);
  node_registry_.update(local_status_, control_session_.activeConfig(),
                        distributed_state_.remoteStatuses(), distributed_state_.remoteStatusCount(),
                        now_ms);
  global_match_state_.update(game_mode_engine_.state(), distributed_state_.networkSummary(),
                             node_registry_.summary(), control_session_.snapshot());
}

void App::processTouch(const uint32_t now_ms, bool& ui_changed, bool& config_changed) {
  TouchEvent event{};
  while (touch_input_.pollEvent(event)) {
    ui_changed = ui_manager_.handleAction(event.action, now_ms) || ui_changed;
    config_changed = applyUiAction(event.action, now_ms) || config_changed;
  }
}

bool App::applyUiAction(const UiNavigationAction action, const uint32_t now_ms) {
  const UiNavigationState previous_navigation = ui_manager_.state();
  bool changed = false;

  switch (action) {
    case UiNavigationAction::Increment:
    case UiNavigationAction::Decrement:
    case UiNavigationAction::ToggleOption:
    case UiNavigationAction::Select:
      changed = applyScreenEdit(action, now_ms);
      break;

    case UiNavigationAction::Confirm:
      if (previous_navigation.current_screen == UiScreenId::Confirm) {
        switch (previous_navigation.pending_message_type) {
          case MessageType::CONFIG_PUSH:
            if (control_session_.applyDraftLocal(now_ms)) {
              changed = true;
              match_config_announce_pending_ = true;
              applyActiveConfig(now_ms);
            }
            changed = control_session_.requestConfigPush(now_ms) || changed;
            break;
          case MessageType::MATCH_START:
            changed = control_session_.requestMatchStart(now_ms) || changed;
            if (changed) {
              match_config_announce_pending_ = true;
              applyActiveConfig(now_ms);
            }
            break;
          case MessageType::MATCH_STOP:
            changed = control_session_.requestMatchStop(now_ms) || changed;
            if (changed) {
              match_config_announce_pending_ = true;
              applyActiveConfig(now_ms);
            }
            break;
          case MessageType::MATCH_RESET:
            changed = control_session_.requestMatchReset(now_ms) || changed;
            if (changed) {
              match_config_announce_pending_ = true;
              applyActiveConfig(now_ms);
            }
            break;
          default:
            break;
        }
      }
      break;

    case UiNavigationAction::QueueConfigPush:
    case UiNavigationAction::QueueMatchStart:
    case UiNavigationAction::QueueMatchStop:
    case UiNavigationAction::QueueMatchReset:
    case UiNavigationAction::OpenDashboard:
    case UiNavigationAction::OpenModeSelect:
    case UiNavigationAction::OpenMatchConfig:
    case UiNavigationAction::OpenNodeMonitor:
    case UiNavigationAction::OpenGlobalStatus:
    case UiNavigationAction::OpenConfirm:
    case UiNavigationAction::NextItem:
    case UiNavigationAction::PreviousItem:
    case UiNavigationAction::Back:
    case UiNavigationAction::Cancel:
    case UiNavigationAction::None:
      break;
  }

  return changed;
}

bool App::applyScreenEdit(const UiNavigationAction action, const uint32_t now_ms) {
  const UiNavigationState& navigation = ui_manager_.state();
  bool changed = false;

  if (navigation.current_screen == UiScreenId::ModeSelect) {
    static constexpr GameModeType kModes[] = {GameModeType::DOMINATION_SIMPLE,
                                              GameModeType::CONQUEST_SUPERIORITY,
                                              GameModeType::KING_OF_THE_HILL,
                                              GameModeType::RUSH_OR_SECTOR};
    if (action == UiNavigationAction::Select &&
        navigation.selected_index < (sizeof(kModes) / sizeof(kModes[0]))) {
      changed = control_session_.selectGameMode(kModes[navigation.selected_index], now_ms);
    } else if (action == UiNavigationAction::Increment) {
      changed = control_session_.selectGameMode(
          cycleGameMode(control_session_.draftConfig().game_mode, 1), now_ms);
    } else if (action == UiNavigationAction::Decrement) {
      changed = control_session_.selectGameMode(
          cycleGameMode(control_session_.draftConfig().game_mode, -1), now_ms);
    }
  } else if (navigation.current_screen == UiScreenId::MatchConfig) {
    switch (navigation.selected_index) {
      case 0:
        if (action == UiNavigationAction::Increment) {
          changed = control_session_.selectGameMode(
              cycleGameMode(control_session_.draftConfig().game_mode, 1), now_ms);
        } else if (action == UiNavigationAction::Decrement) {
          changed = control_session_.selectGameMode(
              cycleGameMode(control_session_.draftConfig().game_mode, -1), now_ms);
        }
        break;
      case 1:
        if (action == UiNavigationAction::Increment) {
          changed = control_session_.setActiveNodeCount(
              static_cast<uint8_t>(control_session_.draftConfig().active_node_count + 1U), now_ms);
        } else if (action == UiNavigationAction::Decrement &&
                   control_session_.draftConfig().active_node_count > 1U) {
          changed = control_session_.setActiveNodeCount(
              static_cast<uint8_t>(control_session_.draftConfig().active_node_count - 1U), now_ms);
        }
        break;
      case 2:
        if (action == UiNavigationAction::Increment) {
          changed = control_session_.cycleTopologyPreset(1, now_ms);
        } else if (action == UiNavigationAction::Decrement) {
          changed = control_session_.cycleTopologyPreset(-1, now_ms);
        }
        break;
      case 3:
        if (action == UiNavigationAction::Increment) {
          changed = control_session_.setRoundTimeLimitSeconds(
              static_cast<uint16_t>(control_session_.draftConfig().round_time_limit_seconds + 60U),
              now_ms);
        } else if (action == UiNavigationAction::Decrement &&
                   control_session_.draftConfig().round_time_limit_seconds > 60U) {
          changed = control_session_.setRoundTimeLimitSeconds(
              static_cast<uint16_t>(control_session_.draftConfig().round_time_limit_seconds - 60U),
              now_ms);
        }
        break;
      case 4:
        if (action == UiNavigationAction::ToggleOption) {
          changed =
              control_session_.setObserverOnly(!control_session_.draftConfig().observer_only_mode,
                                               now_ms) ||
              changed;
        } else if (action == UiNavigationAction::Select) {
          changed =
              control_session_.setConfigPushEnabled(
                  !control_session_.draftConfig().config_push_enabled, now_ms) ||
              changed;
        }
        break;
      case 5:
        if (action == UiNavigationAction::Select) {
          changed = control_session_.applyDraftLocal(now_ms);
          if (changed) {
            match_config_announce_pending_ = true;
            applyActiveConfig(now_ms);
          }
        }
        break;
      default:
        break;
    }
  }

  if (changed) {
    bumpLocalStatusTick(now_ms);
  }

  return changed;
}

void App::applyActiveConfig(const uint32_t now_ms) {
  distributed_state_.setMatchConfig(control_session_.activeConfig());
  game_mode_engine_.setMatchConfig(control_session_.activeConfig(), now_ms);
  refreshModels(now_ms);
}

void App::sendStateAnnouncements(const uint32_t now_ms, const ScheduleFlags& flags) {
  if (!lora_manager_.available() || !config::flags::kEnableDistributedState) {
    return;
  }

  if (!match_config_announce_pending_ && !flags.heartbeat_tick) {
    return;
  }

  const MessageType message_type =
      match_config_announce_pending_ ? MessageType::MATCH_CONFIG_ANNOUNCE
                                     : MessageType::ORGANIZER_HEARTBEAT;
  StatePacket packet =
      distributed_state_.makePacket(local_status_, control_session_.activeConfig(), message_type,
                                    now_ms);
  if (lora_manager_.sendPacket(packet)) {
    match_config_announce_pending_ = false;
    bumpLocalStatusTick(now_ms);
  }
}

void App::sendPendingControlMessages(const uint32_t now_ms) {
  if (!lora_manager_.available() || !config::flags::kEnableOrganizerMessages) {
    return;
  }

  PendingControlMessage pending_message{};
  if (!control_session_.consumePendingControlMessage(pending_message, now_ms)) {
    return;
  }

  if (lora_manager_.sendControlPacket(pending_message.packet)) {
    control_session_.acknowledgeControlPlaceholder(now_ms);
    bumpLocalStatusTick(now_ms);
  }
}

void App::bumpLocalStatusTick(const uint32_t now_ms) {
  ++local_status_.logical_tick;
  local_status_.last_update_ms = now_ms;
  local_status_.display_ready = bringup_.display_ready;
  local_status_.lora_ready = bringup_.lora_ready;
  local_status_.degraded_mode = !bringup_.lora_ready || distributed_state_.networkSummary().degraded;
}

}  // namespace iop
