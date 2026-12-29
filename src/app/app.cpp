#include "app/app.h"

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#include "config/app_config.h"
#include "config/feature_flags.h"
#include "config/node_config.h"
#include "hal/node_provisioning.h"
#include "hal/field_diagnostics.h"
#include "hal/relay_codes.h"
#include "hal/conquest_storage.h"

namespace iop {
namespace {
// Captura conserva su aviso de la maquina territorial. Los relevos se senalizan por fases.
bool conquestSignalOn(const LocalRelay::Signal signal, const uint32_t elapsed) {
  using Signal = LocalRelay::Signal;
  switch (signal) {
    case Signal::Wrong: return elapsed < 400;
    case Signal::Unlocked: return elapsed < 100 || (elapsed >= 260 && elapsed < 800);
    case Signal::Complete: return elapsed < 200 || (elapsed >= 400 && elapsed < 600);
    case Signal::Victory: return elapsed < 1200 || (elapsed >= 1600 && elapsed < 2400);
    default: return false;
  }
}
}

void App::begin() {
  identity_ready_ = NodeProvisioning::load();
  bringup_ = board_init_.begin(buttons_, keypad_, outputs_, buzzer_, spi_bus_, display_manager_,
                               lora_manager_);

  const uint32_t now_ms = millis();
  boot_banner_since_ms_ = now_ms;
  char node_line[16];
  snprintf(node_line, sizeof(node_line), "NODE %u", config::node::current().node_id);
  display_manager_.showBootBanner("IOP DOMINION", node_line, "DISPLAY OK");
  if (!identity_ready_) {
    display_manager_.showBootBanner("SIN IDENTIDAD", "USAR INSTALADOR", "LORA SIN TX");
    FieldDiagnostics::identityRequired();
    return;
  }

  self_test_requested_ = config::flags::kSelfTestAutostart || shouldEnterSelfTest(now_ms);
  self_test_finished_ = !self_test_requested_;

  if (self_test_requested_) {
    self_test_.begin(true, millis(), bringup_);
  }
}

void App::update() {
  if (!identity_ready_) return;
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

  updateRuntimeInputs(now_ms);
  updateBluetooth(now_ms);

  if (local_mode_selector_.active()) {
    runModeSelectorLoop(now_ms);
    return;
  }

  if (match_config_.game_mode == GameModeType::DATA_DOWNLOAD) runMissionLoop(now_ms);
  else runNormalLoop(now_ms);
  logFieldStatus(now_ms);
}

void App::logFieldStatus(const uint32_t now_ms) {
  if (match_config_.game_mode == GameModeType::LOCAL_RELAY ||
      !config::node::kFieldProfile || !config::flags::kEnableSerialLog ||
      now_ms - last_field_log_ms_ < 2000UL) return;
  last_field_log_ms_ = now_ms;
  const auto& rf = lora_manager_.statistics();
  const auto& global = game_mode_engine_.state();
  for (uint8_t i = 0; i < match_config_.active_node_count; ++i) {
    const uint8_t peer = match_config_.active_node_ids[i];
    if (peer == config::node::current().node_id) continue;
    const auto& remote = distributed_state_.remoteStatuses()[remoteIndexFromNodeId(peer)];
    const auto& signal = rf.peers[remoteIndexFromNodeId(peer)];
    FieldDiagnosticFrame frame{};
    frame.node = config::node::current().node_id;
    frame.peer = peer;
    frame.mode = static_cast<uint8_t>(match_config_.game_mode);
    frame.points = match_config_.active_node_count;
    frame.revision = match_config_.config_revision;
    frame.radio_ready = lora_manager_.available();
    frame.tx = rf.tx_ok; frame.tx_failed = rf.tx_failed;
    frame.rx = signal.received; frame.rejected = rf.rx_rejected;
    frame.seen = remote.ever_seen; frame.health = remoteHealthShortName(remote.health);
    frame.age_ms = remote.ever_seen ? now_ms - remote.last_seen_ms : 0;
    frame.rssi = signal.rssi; frame.snr = signal.snr;
    frame.owner = teamShortName(remote.owner);
    frame.blue_tickets = global.blue_tickets_remaining;
    frame.red_tickets = global.red_tickets_remaining;
    FieldDiagnostics::write(frame);
  }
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
  control_inputs_.begin(now_ms, buttons_.snapshot());
  if (config::flags::kEnableSerialLog && config::flags::kLogLevel >= 2) {
    Serial.printf("[INPUT] BOOT BUTTON_BLUE=%u BUTTON_RED=%u\n",
                  buttons_.snapshot().blue_pressed, buttons_.snapshot().red_pressed);
  }
  buildDefaultRuntimeSettings(runtime_settings_);
  settings_persisted_ = settings_storage_.load(runtime_settings_);
  // El perfil de un solo bando fuerza DATA en RAM, sin reescribir ajustes NVS.
  if (config::node::current().fixed_mission_army != 0)
    runtime_settings_.mode = GameModeType::DATA_DOWNLOAD;
  buildDefaultMatchConfig(match_config_, config::node::current().node_id,
                          config::node::current().role);
  applyRuntimeSettingsToMatch(runtime_settings_, match_config_);
  initializeCapture(now_ms);
  game_logic_.setSelfTestActive(self_test_active, now_ms);
  match_config_.config_revision = runtime_settings_.revision;
  download_mission_.begin(runtime_settings_.mission);
  display_manager_.setMissionPointCount(runtime_settings_.mission.point_count);
  initializeMissionInput(now_ms);
  for (auto& army : logged_mission_states_)
    for (auto& state : army) state = MissionPointState::Pending;
  if (config::flags::kEnableSerialLog) Serial.printf("[FW] %s\n", config::app::kFirmwareBuild);
  if (config::flags::kEnableSerialLog && match_config_.game_mode == GameModeType::DATA_DOWNLOAD) {
    Serial.printf("[MISSION] %u puntos, %lu ms por punto, credenciales %s\n",
                  download_mission_.status().point_count,
                  static_cast<unsigned long>(download_mission_.status().duration_ms),
                  download_mission_.demoCredentials() ? "DEMO" : "configuradas");
    if (config::node::current().fixed_mission_army != 0)
      Serial.printf("[MISSION] BANDO FIJO %s; entrada directa de coordenadas\n",
                    missionArmyCode(download_mission_.army()));
    for (uint8_t i = 0; i < download_mission_.status().point_count; ++i)
      Serial.printf("[MISSION] P%u %s\n", i + 1U, download_mission_.pointName(i));
  }
  distributed_state_.begin(config::node::current().node_id, match_config_,
                           config::flags::kEnableDistributedState, lora_ready, now_ms);
  game_mode_engine_.begin(match_config_, config::node::current().node_id, now_ms);

  local_mode_selector_.begin(config::flags::kEnableLocalModeSelector);
  if (config::flags::kEnableBluetooth && !config::flags::kSelfTestAutostart) {
    const bool bluetooth_ready = bluetooth_.begin(config::node::current().node_id);
    if (config::flags::kEnableSerialLog) {
      Serial.printf("[BT] IOP-Dominion-%u %s CONFIG=%s\n", config::node::current().node_id,
                    bluetooth_ready ? "READY" : "FAIL", settings_persisted_ ? "NVS" : "DEFAULT");
    }
  } else if (!config::flags::kEnableBluetooth && config::flags::kEnableSerialLog) {
    Serial.println("[BT] DISABLED");
  }
  mode_selector_gesture_latched_ = false;
  if (config::flags::kEnableLocalModeSelector && config::flags::kLocalModeSelectorAutostart &&
      config::node::current().role != NodeRole::Organizer) {
    local_mode_selector_.open(match_config_, now_ms);
    match_config_broadcast_pending_ = false;
  } else {
    match_config_broadcast_pending_ = true;
  }

  const bool mission_mode = match_config_.game_mode == GameModeType::DATA_DOWNLOAD;
  outputs_.apply(mission_mode ? download_mission_.buildOutputFrame()
                              : game_logic_.buildOutputFrame(), now_ms);
  buzzer_.setMode(mission_mode ? BuzzerMode::Off : game_logic_.buzzerMode());
  buzzer_.update(now_ms);

  if (display_manager_.available()) {
    if (local_mode_selector_.active()) {
      display_manager_.showModeSelector(local_mode_selector_.workingConfig(),
                                        local_mode_selector_.state());
    } else if (match_config_.game_mode == GameModeType::DATA_DOWNLOAD) {
      display_manager_.showMission(download_mission_, mission_input_, lora_ready, now_ms, true);
    } else if (match_config_.game_mode == GameModeType::LOCAL_RELAY) {
      display_manager_.showRelay(game_logic_.localStatus(), local_relay_, now_ms);
    } else {
      updateGlobalMatch(now_ms);
      display_manager_.update(game_logic_.localStatus(), distributed_state_.networkSummary(),
                              match_config_, game_mode_engine_.state(),
                              distributed_state_.remoteStatuses(),
                              distributed_state_.remoteStatusCount(), now_ms, true);
    }
  }
}

void App::initializeMissionInput(const uint32_t now_ms) {
  const uint8_t fixed_army = config::node::current().fixed_mission_army;
  if (fixed_army == 0) {
    mission_input_.begin();
    return;
  }
  const MissionArmy army = fixed_army == 1 ? MissionArmy::USA : MissionArmy::ESP;
  mission_input_.begin(army);
  mission_input_.prepareArmy(army, download_mission_, now_ms);
}

void App::updateRuntimeInputs(const uint32_t now_ms) {
  buttons_.update(now_ms);
  keypad_.update(now_ms);
  const bool log_inputs = config::flags::kEnableSerialLog && config::flags::kLogLevel >= 2;
  const ButtonSnapshot& physical = buttons_.snapshot();
  if (log_inputs && (physical.blue_edge_pressed || physical.blue_edge_released)) {
    Serial.printf("[INPUT] t=%lu BUTTON_BLUE %s\n", static_cast<unsigned long>(now_ms),
                  physical.blue_pressed ? "PRESSED" : "RELEASED");
  }
  if (log_inputs && (physical.red_edge_pressed || physical.red_edge_released)) {
    Serial.printf("[INPUT] t=%lu BUTTON_RED %s\n", static_cast<unsigned long>(now_ms),
                  physical.red_pressed ? "PRESSED" : "RELEASED");
  }
  KeypadEvent event{};
  const bool relay_mode = match_config_.game_mode == GameModeType::LOCAL_RELAY &&
                          !local_mode_selector_.active();
  while (keypad_.popEvent(event)) {
    const bool mission_mode = match_config_.game_mode == GameModeType::DATA_DOWNLOAD &&
                              !local_mode_selector_.active();
    // No registrar teclas que podrian revelar la contraseña de la mision.
    if (log_inputs && !mission_mode && !relay_mode) {
      Serial.printf("[INPUT] t=%lu KEY=%c %s\n", static_cast<unsigned long>(now_ms), event.key,
                    event.type == KeypadEventType::Pressed ? "PRESSED" : "RELEASED");
    }
    if (mission_mode && event.type == KeypadEventType::Pressed) {
      mission_input_.onKey(event.key, download_mission_, now_ms);
    }
    if (relay_mode && event.type == KeypadEventType::Pressed) {
      if (local_relay_.editing()) relay_keys_suppressed_ = true;
      local_relay_.onKey(event.key, game_logic_.localStatus(), now_ms, conquestCode,
                         ConquestStorage::save);
    }
  }
  const bool blue_key = keypad_.isPressed(config::app::kBlueControlKey);
  const bool red_key = keypad_.isPressed(config::app::kRedControlKey);
  if (!blue_key && !red_key) relay_keys_suppressed_ = false;
  const bool capture_keys = !relay_mode || (!local_relay_.editing() && !relay_keys_suppressed_);
  control_inputs_.update(physical, capture_keys && blue_key, capture_keys && red_key, now_ms);
}

void App::runModeSelectorLoop(const uint32_t now_ms) {
  game_mode_engine_.pauseTimedMatch(now_ms);
  const ScheduleFlags flags = scheduler_.update(now_ms);

  if (flags.selector_tick) {
    local_mode_selector_.update(now_ms, control_inputs_.snapshot());
    control_inputs_.clearEdges();
    if (display_manager_.available()) {
      display_manager_.showModeSelector(local_mode_selector_.workingConfig(),
                                        local_mode_selector_.state());
    }
  }

  MatchConfig confirmed_config{};
  if (local_mode_selector_.consumeConfirmedConfig(confirmed_config)) {
    match_config_ = confirmed_config;
    copyMatchToRuntimeSettings(match_config_, runtime_settings_);
    applyRuntimeSettingsToMatch(runtime_settings_, match_config_);
    initializeCapture(now_ms);
    settings_persisted_ = false;
    distributed_state_.setMatchConfig(match_config_);
    game_mode_engine_.setMatchConfig(match_config_, now_ms);
    if (match_config_.game_mode != GameModeType::LOCAL_RELAY) updateGlobalMatch(now_ms);
    match_config_broadcast_pending_ = true;

    if (display_manager_.available()) {
      if (match_config_.game_mode == GameModeType::DATA_DOWNLOAD) {
        display_manager_.showMission(download_mission_, mission_input_, lora_manager_.available(),
                                     now_ms, true);
      } else if (match_config_.game_mode == GameModeType::LOCAL_RELAY) {
        display_manager_.showRelay(game_logic_.localStatus(), local_relay_, now_ms);
      } else display_manager_.update(game_logic_.localStatus(), distributed_state_.networkSummary(),
                              match_config_, game_mode_engine_.state(),
                              distributed_state_.remoteStatuses(),
                              distributed_state_.remoteStatusCount(), now_ms, true);
    }
  }
}

const char* App::editSettingsError() const {
  const auto& controls = control_inputs_.snapshot();
  return configurationEditError(local_mode_selector_.active(),
      match_config_.organizer_present || match_config_.config_locked ||
          match_config_.local_node_role == NodeRole::Organizer,
      controls.blue_pressed || controls.red_pressed, game_logic_.localStatus().state,
      download_mission_.status().active_point != kNoMissionPoint);
}

void App::initializeCapture(const uint32_t now_ms) {
  const bool relay = match_config_.game_mode == GameModeType::LOCAL_RELAY;
  const bool standalone_conquest = match_config_.game_mode == GameModeType::CONQUEST_SUPERIORITY &&
                                    match_config_.active_node_count == 1;
  auto parameters = runtime_settings_.local;
  if (relay) {
    parameters.token_duration_ms = config::game::kRelayTokenMs;
    parameters.total_tokens = config::game::kRelayTokens;
  }
  ConquestRecord conquest{};
  if (config::node::current().node_id == 1 || config::node::current().node_id == 2)
    ConquestStorage::load(conquest);
  local_relay_.restore(conquest);
  game_logic_.begin(now_ms, parameters, relay ? local_relay_.owner() : Team::None,
                    (relay || standalone_conquest) ? CaptureControls::AllowChallenge
                                                  : CaptureControls::Exclusive);
  relay_keys_suppressed_ = false;
  game_logic_.setSubsystemHealth(display_manager_.available(), lora_manager_.available(),
      !display_manager_.available() || (!relay && !lora_manager_.available()), now_ms);
}

void App::resetRuntimeSession(const uint32_t now_ms) {
  applyRuntimeSettingsToMatch(runtime_settings_, match_config_);
  initializeCapture(now_ms);
  download_mission_.begin(runtime_settings_.mission);
  display_manager_.setMissionPointCount(runtime_settings_.mission.point_count);
  initializeMissionInput(now_ms);
  for (auto& army : logged_mission_states_)
    for (auto& state : army) state = MissionPointState::Pending;
  control_inputs_.begin(now_ms, buttons_.snapshot());
  local_mode_selector_.begin(config::flags::kEnableLocalModeSelector);
  distributed_state_.setMatchConfig(match_config_);
  game_mode_engine_.setMatchConfig(match_config_, now_ms);
  match_config_broadcast_pending_ = true;
  outputs_.apply(OutputFrame{}, now_ms);
  buzzer_.setMode(BuzzerMode::Off);
}

bool App::updateGlobalMatch(const uint32_t now_ms) {
  const bool changed = game_mode_engine_.update(match_config_, game_logic_.localStatus(),
      distributed_state_.remoteStatuses(), distributed_state_.remoteStatusCount(), now_ms,
      distributed_state_.matchProgress(now_ms));
  match_config_.organizer_present = game_mode_engine_.state().organizer_present;
  return changed;
}

void App::updateBluetooth(const uint32_t now_ms) {
  if (!config::flags::kEnableBluetooth) return;
  bluetooth_.update(now_ms);
#if IOP_ENABLE_BLUETOOTH
  firmware_update_.update(now_ms);
  if (firmware_update_.restarting()) return;
#endif
  if (!bluetooth_.connected() || bluetooth_.session() != bluetooth_session_) {
#if IOP_ENABLE_BLUETOOTH
    firmware_update_.abort();
#endif
    bluetooth_access_.disconnect();
    bluetooth_session_ = bluetooth_.session();
  }
  if (!bluetooth_.readFrame(now_ms)) return;
  if (bluetooth_.session() != bluetooth_session_) {
    bluetooth_access_.disconnect();
    return;
  }
  // Muestrear el tiempo antes de construir telemetria o procesar una mutacion.
  if (match_config_.game_mode == GameModeType::DATA_DOWNLOAD) download_mission_.update(now_ms);
  const char* error = nullptr;
  if (bluetooth_.frameOverflowed()) {
    bluetooth_command_ = BluetoothCommand{};
    error = "FRAME_SIZE";
  } else {
    error = decodeBluetoothCommand(bluetooth_.frame(), runtime_settings_, bluetooth_command_);
  }
  const auto operation = bluetooth_command_.operation;
  const bool ota = operation >= BluetoothOperation::OtaBegin && operation <= BluetoothOperation::OtaAbort;
  if (error == nullptr && operation == BluetoothOperation::Auth) {
#if IOP_ENABLE_BLUETOOTH
    firmware_update_.abort();
#endif
    error = bluetooth_access_.authenticate(bluetooth_command_.pin, runtime_settings_, now_ms);
  } else if (error == nullptr && !bluetooth_access_.authenticated()) error = "UNAUTHORIZED";
#if IOP_ENABLE_BLUETOOTH
  else if (error == nullptr && ota) {
    if (operation != BluetoothOperation::OtaAbort) error = editSettingsError();
    if (error) firmware_update_.abort();
    else error = firmware_update_.process(bluetooth_command_, now_ms);
  } else if (error == nullptr && firmware_update_.active()) error = "OTA_BUSY";
#endif
  else if (error == nullptr && operation == BluetoothOperation::Set) {
    error = editSettingsError();
    if (error == nullptr && bluetooth_command_.base_revision != match_config_.config_revision)
      error = "CONFLICT";
    bluetooth_command_.settings.revision = match_config_.config_revision == UINT16_MAX
                                             ? 1 : match_config_.config_revision + 1;
    if (error == nullptr && !settings_storage_.save(bluetooth_command_.settings)) error = "STORAGE";
    if (error == nullptr) {
      runtime_settings_ = bluetooth_command_.settings;
      settings_persisted_ = true;
      bumpMatchConfigRevision(match_config_);
      resetRuntimeSession(now_ms);
    }
  } else if (error == nullptr && operation == BluetoothOperation::SelectArmy) {
    if (match_config_.game_mode != GameModeType::DATA_DOWNLOAD) error = "MODE";
    else {
      error = editSettingsError();
      if (error == nullptr && !mission_input_.prepareArmy(bluetooth_command_.army, download_mission_, now_ms))
        error = "BUSY";
    }
  } else if (error == nullptr && operation == BluetoothOperation::Pause) {
    if (match_config_.game_mode != GameModeType::DATA_DOWNLOAD) error = "MODE";
    else {
      mission_input_.cancel(download_mission_, now_ms);
      logMissionChanges(now_ms);
    }
  } else if (error == nullptr && operation == BluetoothOperation::Reset) {
    error = editSettingsError();
    if (error == nullptr && match_config_.game_mode == GameModeType::LOCAL_RELAY)
      error = "CONQUEST_USE_NEW_MATCH";
    if (error == nullptr && gameModeUsesMatchProgress(match_config_.game_mode)) {
      auto reset_settings = runtime_settings_;
      reset_settings.revision = match_config_.config_revision == UINT16_MAX
                                    ? 1 : match_config_.config_revision + 1U;
      if (!settings_storage_.save(reset_settings)) {
        error = "STORAGE";
      } else {
        runtime_settings_ = reset_settings;
        match_config_.config_revision = reset_settings.revision;
        settings_persisted_ = true;
      }
    }
    if (error == nullptr) resetRuntimeSession(now_ms);
  } else if (error == nullptr && operation == BluetoothOperation::ConquestStart) {
    error = editSettingsError();
    if (error == nullptr && match_config_.game_mode != GameModeType::LOCAL_RELAY) error = "MODE";
    if (error == nullptr) {
      const auto& current = local_relay_.config();
      const auto& proposed = bluetooth_command_.conquest;
      if (current.match_id == proposed.match_id) {
        if (current.interval_ms != proposed.interval_ms ||
            memcmp(current.key, proposed.key, sizeof(current.key)) != 0) error = "CONFLICT";
      } else {
        ConquestRecord fresh{};
        fresh.config = proposed;
        if (!ConquestStorage::save(fresh)) error = "STORAGE";
        else resetRuntimeSession(now_ms);
      }
    }
  }

  BluetoothSnapshot snapshot{};
#if IOP_ENABLE_BLUETOOTH
  snapshot.ota_profile = FirmwareUpdate::profile();
#endif
  snapshot.node_id = config::node::current().node_id;
  snapshot.revision = match_config_.config_revision;
  snapshot.persisted = settings_persisted_;
  snapshot.radio_ready = lora_manager_.available();
  snapshot.locked = match_config_.organizer_present || match_config_.config_locked;
  snapshot.capture_state = game_logic_.localStatus().state;
  snapshot.mission = &download_mission_;
  if (match_config_.game_mode != GameModeType::DATA_DOWNLOAD &&
      match_config_.game_mode != GameModeType::LOCAL_RELAY)
    snapshot.territorial = &game_mode_engine_.state();
  snapshot.now_ms = now_ms;
  snapshot.display_ready = display_manager_.available();
  snapshot.mode = match_config_.game_mode;
  if (snapshot.node_id == 1 || snapshot.node_id == 2) {
    snapshot.conquest = &local_relay_;
    if (snapshot.mode == GameModeType::LOCAL_RELAY)
      snapshot.relay_owner = game_logic_.localStatus().owner;
  }
  snapshot.input_stage = static_cast<uint8_t>(mission_input_.stage());
  const bool include_config = operation == BluetoothOperation::Get || operation == BluetoothOperation::Set;
  const size_t length = encodeBluetoothReply(bluetooth_.responseBuffer(),
      config::bluetooth::kMaxFrameBytes + 1, bluetooth_command_, error,
      include_config && error == nullptr ? &runtime_settings_ : nullptr,
      !ota && operation != BluetoothOperation::Auth && error == nullptr ? &snapshot : nullptr);
  bluetooth_.sendResponse(length);
  if (config::flags::kEnableSerialLog && operation != BluetoothOperation::Get && operation != BluetoothOperation::Status &&
      (operation != BluetoothOperation::OtaWrite || error)) {
    Serial.printf("[BT] command=%u %s\n", static_cast<unsigned>(operation), error ? error : "OK");
  }
}

void App::logMissionChanges(const uint32_t now_ms) {
  const auto& status = download_mission_.status();
  auto& logged = logged_mission_states_[static_cast<uint8_t>(download_mission_.army())];
  for (uint8_t i = 0; i < status.point_count; ++i) {
    if (logged[i] == status.points[i].state) continue;
    logged[i] = status.points[i].state;
    if (config::flags::kEnableSerialLog) {
      const char* text = status.points[i].state == MissionPointState::Downloading ? "DESCARGANDO"
                         : status.points[i].state == MissionPointState::Paused ? "PAUSADO"
                         : status.points[i].state == MissionPointState::Complete ? "COMPLETO" : "PENDIENTE";
      Serial.printf("[MISSION] t=%lu %s P%u %s restante=%lu ms\n",
                    static_cast<unsigned long>(now_ms), missionArmyCode(download_mission_.army()), i + 1U, text,
                    static_cast<unsigned long>(download_mission_.remainingMs(i)));
    }
  }
}

void App::runMissionLoop(const uint32_t now_ms) {
  const ScheduleFlags flags = scheduler_.update(now_ms);
  const bool lora_ready = lora_manager_.available();
  distributed_state_.setTransportHealth(lora_ready);
  if (flags.radio_poll_tick && lora_ready) {
    StatePacket packet{};
    while (lora_manager_.pollReceive(packet)) distributed_state_.applyPacket(packet, now_ms);
  }
  if (flags.remote_review_tick) distributed_state_.reviewTimeouts(now_ms);
  if (flags.global_match_tick) {
    updateGlobalMatch(now_ms);
  }

  const auto& physical = buttons_.snapshot();
  const uint32_t both_held_ms = physical.blue_held_ms < physical.red_held_ms
                                  ? physical.blue_held_ms : physical.red_held_ms;
  if (!physical.blue_pressed || !physical.red_pressed) mode_selector_gesture_latched_ = false;
  const bool selector_allowed = config::flags::kEnableLocalModeSelector &&
                                match_config_.local_node_role != NodeRole::Organizer &&
                                !match_config_.organizer_present;
  if (selector_allowed && !mode_selector_gesture_latched_ && physical.blue_pressed && physical.red_pressed &&
      both_held_ms >= config::app::kModeSelectorHoldOpenMs) {
    mission_input_.cancel(download_mission_, now_ms);
    local_mode_selector_.open(match_config_, now_ms);
    mode_selector_gesture_latched_ = true;
    if (local_mode_selector_.active()) {
      logMissionChanges(now_ms);
      control_inputs_.clearEdges();
      outputs_.apply(OutputFrame{}, now_ms);
      buzzer_.setMode(BuzzerMode::Off);
      buzzer_.update(now_ms);
      display_manager_.showModeSelector(local_mode_selector_.workingConfig(), local_mode_selector_.state());
      return;
    }
  }
  // Mantener el boton propio no bloquea una pulsacion rival, incluso con ambos activos.
  if (physical.blue_edge_pressed)
    mission_input_.onArmyButton(MissionArmy::USA, download_mission_, now_ms);
  if (physical.red_edge_pressed)
    mission_input_.onArmyButton(MissionArmy::ESP, download_mission_, now_ms);
  download_mission_.update(now_ms);
  logMissionChanges(now_ms);
  control_inputs_.clearEdges();

  // Parpadeo en descarga y fijo al completar; formularios y servicio sin luz.
  outputs_.apply(mission_input_.stage() == MissionInputStage::Overview
                     ? download_mission_.buildOutputFrame() : OutputFrame{}, now_ms);
  buzzer_.setMode(BuzzerMode::Off);
  buzzer_.update(now_ms);
  display_manager_.showMission(download_mission_, mission_input_, lora_ready, now_ms);

  if (config::flags::kEnableDistributedState && lora_ready &&
      (match_config_broadcast_pending_ || flags.heartbeat_tick)) {
    LocalNodeStatus status = game_logic_.localStatus();
    status.state = ControlState::NEUTRAL_IDLE;
    status.owner = status.active_team = Team::None;
    status.capture_progress_percent = 0;
    status.display_ready = display_manager_.available();
    status.lora_ready = lora_ready;
    status.degraded_mode = !status.display_ready || !lora_ready;
    const MessageType type = match_config_broadcast_pending_
                                 ? MessageType::MATCH_CONFIG_ANNOUNCE : MessageType::HEARTBEAT;
    if (lora_manager_.sendPacket(distributed_state_.makePacket(status, match_config_, type, now_ms))) {
      match_config_broadcast_pending_ = false;
    }
  }
}

void App::runNormalLoop(const uint32_t now_ms) {
  const ScheduleFlags flags = scheduler_.update(now_ms);
  const bool relay = match_config_.game_mode == GameModeType::LOCAL_RELAY;
  const bool display_ready = display_manager_.available();
  const bool lora_ready = !relay && lora_manager_.available();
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

  const MatchProgress previous_progress = game_mode_engine_.state().progress;
  const bool timed_mode = gameModeUsesMatchProgress(match_config_.game_mode);
  bool global_changed = false;
  if (!relay && (flags.global_match_tick || remote_changed || (timed_mode && flags.logic_tick)))
    global_changed = updateGlobalMatch(now_ms);

  if (flags.input_tick) {
    const ButtonSnapshot& buttons = control_inputs_.snapshot();
    if (!buttons.blue_pressed || !buttons.red_pressed) {
      mode_selector_gesture_latched_ = false;
    }

    const bool selector_allowed =
        config::flags::kEnableLocalModeSelector &&
        game_logic_.localStatus().role != NodeRole::Organizer &&
        !match_config_.organizer_present &&
        (game_logic_.localStatus().state == ControlState::NEUTRAL_IDLE ||
         (relay ? local_relay_.winner() != Team::None : !game_mode_engine_.state().local_node_capturable));
    const uint32_t both_held_ms =
        (buttons.blue_held_ms < buttons.red_held_ms) ? buttons.blue_held_ms : buttons.red_held_ms;

    if (selector_allowed && !mode_selector_gesture_latched_ && buttons.blue_pressed &&
        buttons.red_pressed && both_held_ms >= config::app::kModeSelectorHoldOpenMs) {
      local_mode_selector_.open(match_config_, now_ms);
      control_inputs_.clearEdges();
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
    const ControlState previous_state = game_logic_.localStatus().state;
    local_changed = game_logic_.setSubsystemHealth(display_ready, lora_manager_.available(),
                                                   (!display_ready || (!relay && !lora_ready)), now_ms) ||
                    local_changed;
    if (!relay || (local_relay_.ready() && !local_relay_.storageError() &&
                   local_relay_.winner() == Team::None)) {
      local_changed = game_logic_.update(now_ms, control_inputs_.snapshot(),
                        relay ? config::game::kRelayTokens : 0,
                        relay || game_mode_engine_.state().local_node_capturable) || local_changed;
    }
    if (relay) local_relay_.update(game_logic_.localStatus(), now_ms, ConquestStorage::save);
    if (config::flags::kEnableSerialLog && config::flags::kLogLevel >= 2 &&
        previous_state != game_logic_.localStatus().state) {
      const ButtonSnapshot& controls = control_inputs_.snapshot();
      Serial.printf("[GAME] t=%lu %s -> %s BLUE=%u RED=%u HOLD=%lu/%lu\n",
                    static_cast<unsigned long>(now_ms), controlStateShortName(previous_state),
                    controlStateShortName(game_logic_.localStatus().state),
                    controls.blue_pressed, controls.red_pressed,
                    static_cast<unsigned long>(controls.blue_held_ms),
                    static_cast<unsigned long>(controls.red_held_ms));
    }
    control_inputs_.clearEdges();
  }

  if (!relay && local_changed) global_changed = updateGlobalMatch(now_ms) || global_changed;

  auto output = game_logic_.buildOutputFrame();
  buzzer_.setMode(game_logic_.buzzerMode());
  const auto& global = game_mode_engine_.state();
  if (!relay && global.winner != Team::None) {
    output = {};
    output.blue_area_light_on = global.winner == Team::Blue;
    output.red_area_light_on = global.winner == Team::Red;
    buzzer_.setMode(BuzzerMode::Off);
  } else if (!relay && match_config_.game_mode == GameModeType::ESCALATION &&
             objectiveAvailabilityForNode(global, game_logic_.localStatus().node_id) ==
                 ObjectiveAvailability::Disabled) {
    output = {};
    buzzer_.setMode(BuzzerMode::Off);
  }
  const auto signal = relay ? local_relay_.signal(now_ms) : LocalRelay::Signal::None;
  if (signal != LocalRelay::Signal::None && isOwnedState(game_logic_.localStatus().state)) {
    const uint32_t age = local_relay_.signalAge(now_ms);
    const bool lit = conquestSignalOn(signal, age);
    const auto owner = game_logic_.localStatus().owner;
    const bool rival = signal == LocalRelay::Signal::Wrong;
    output.blue_area_light_on = lit && ((owner == Team::Blue && !rival) || (owner == Team::Red && rival));
    output.red_area_light_on = lit && ((owner == Team::Red && !rival) || (owner == Team::Blue && rival));
    if (signal == LocalRelay::Signal::Victory && lit)
      output.blue_area_light_on = output.red_area_light_on = true;
    buzzer_.setMode(lit ? BuzzerMode::Constant : BuzzerMode::Off);
  }
  outputs_.apply(output, now_ms);
  buzzer_.update(now_ms);

  if (display_manager_.available() &&
      (flags.display_tick || local_changed || remote_changed || global_changed)) {
    if (relay) display_manager_.showRelay(game_logic_.localStatus(), local_relay_, now_ms);
    else display_manager_.update(game_logic_.localStatus(), distributed_state_.networkSummary(),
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
  const auto& progress = global.progress;
  if (config::flags::kEnableDistributedState && lora_ready && timed_mode &&
      match_config_.active_node_ids[0] == game_logic_.localStatus().node_id &&
      (flags.heartbeat_tick || progress.winner != previous_progress.winner ||
       progress.running != previous_progress.running ||
       progress.rush_sectors_taken != previous_progress.rush_sectors_taken)) {
    StatePacket packet = distributed_state_.makePacket(game_logic_.localStatus(), match_config_,
                                                       MessageType::MODE_PROGRESS, now_ms);
    writeModeProgress(packet, progress);
    lora_manager_.sendPacket(packet);
  }
}

}  // namespace iop
