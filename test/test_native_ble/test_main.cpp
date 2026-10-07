#include <unity.h>
#include <string.h>
#include <initializer_list>
#include <Arduino.h>
#include "app/app.h"
#include "config/pinout_config.h"
#include "app/ble_application_api.h"
#include "ble/ble_manager.h"
#include "core/game_logic.h"
#include "core/match_config.h"

using namespace iop;
using namespace iop::ble;
void setUp() { fake_arduino::reset(); SPI = SPIClass{}; Serial.feed(""); }
void tearDown() { TEST_ASSERT_FALSE(fake_arduino::invalid_access); }

struct FakeApplication : BleApplicationApi {
  Snapshot snapshot;
  AccessContext context;
  unsigned apply_calls = 0, test_calls = 0, clear_calls = 0;
  Result action_result = Result::Success;
  char name[17]{};
  FakeApplication() {
    snapshot.node = config::node::current();
    buildDefaultMatchConfig(snapshot.match, snapshot.node.node_id, snapshot.node.role);
    context.config_writes_enabled = true;
  }
  Snapshot bleSnapshot(uint32_t) const override { return snapshot; }
  AccessContext bleAccessContext() const override { return context; }
  Result applyBleConfig(const MatchConfig& match, const config::node::NodeRuntimeConfig& node,
                       const char* new_name, uint32_t) override {
    ++apply_calls;
    if (action_result != Result::Success) return action_result;
    snapshot.match = match; snapshot.node = node;
    memcpy(name, new_name, sizeof(name)); snapshot.node.visible_name = name;
    return Result::Success;
  }
  Result runBleSelfTest(uint32_t) override { ++test_calls; return action_result; }
  Result clearBleErrors() override { ++clear_calls; return action_result; }
  void unlock() {
    context.mode = AccessMode::Maintenance; context.physically_unlocked = true;
    context.match_active = false;
  }
};
Request configRequest(FakeApplication& api) {
  Request request; request.command = Command::SetConfig; request.request_id = 0x1234;
  auto packet = encodeConfig(api.snapshot.match, api.snapshot.node);
  memcpy(request.payload, packet.bytes, packet.size); request.payload_size = packet.size;
  return request;
}
void test_config_codec_golden_and_full_name() {
  FakeApplication api;
  api.snapshot.match.superiority_hold_ms = 0x01020304;
  api.snapshot.node.capture_hold_ms = 0x05060708;
  api.snapshot.node.neutralize_hold_ms = 0x090a0b0c;
  api.snapshot.node.visible_name = "ABCDEFGHIJKLMNOP";
  const auto packet = encodeConfig(api.snapshot.match, api.snapshot.node);
  const uint8_t expected[] = {1,1,1,1,3,1,0,4,3,2,1,8,7,6,5,12,11,10,9,
    'A','B','C','D','E','F','G','H','I','J','K','L','M','N','O','P'};
  TEST_ASSERT_EQUAL(kConfigSize, packet.size);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, packet.bytes, sizeof(expected));
  ConfigDto dto;
  TEST_ASSERT_EQUAL(Result::Success, decodeConfig(packet.bytes, packet.size, dto));
  TEST_ASSERT_EQUAL_STRING("ABCDEFGHIJKLMNOP", dto.name);
  TEST_ASSERT_EQUAL_UINT32(0x05060708, dto.capture_hold_ms);
}
void test_command_validation_lengths_versions_and_unknowns() {
  uint8_t bytes[96] = {1,1,0x34,0x12}; Request request;
  TEST_ASSERT_EQUAL(Result::Success, decodeRequest(bytes, 4, request));
  TEST_ASSERT_EQUAL_UINT16(0x1234, request.request_id);
  for (size_t n = 0; n <= sizeof(bytes); ++n)
    if (n != 4) TEST_ASSERT_EQUAL(Result::InvalidArgument, decodeRequest(bytes, n, request));
  TEST_ASSERT_EQUAL(Result::InvalidArgument, decodeRequest(nullptr, 4, request));
  bytes[0] = 2;
  TEST_ASSERT_EQUAL(Result::Unsupported, decodeRequest(bytes, 4, request));
  TEST_ASSERT_EQUAL_UINT16(0x1234, request.request_id);
  bytes[0] = 1; bytes[1] = 99;
  TEST_ASSERT_EQUAL(Result::Unsupported, decodeRequest(bytes, 4, request));
  bytes[1] = 3;
  TEST_ASSERT_EQUAL(Result::InvalidArgument, decodeRequest(bytes, 4, request));
  TEST_ASSERT_EQUAL(Result::Success, decodeRequest(bytes, 39, request));
}
void test_config_validation_padding_ascii_version_and_bounds() {
  FakeApplication api; auto packet = encodeConfig(api.snapshot.match, api.snapshot.node); ConfigDto dto;
  for (size_t n = 0; n < 96; ++n)
    if (n != kConfigSize) TEST_ASSERT_EQUAL(Result::InvalidArgument, decodeConfig(packet.bytes, n, dto));
  TEST_ASSERT_EQUAL(Result::InvalidArgument, decodeConfig(nullptr, kConfigSize, dto));
  packet.bytes[0] = 2;
  TEST_ASSERT_EQUAL(Result::Unsupported, decodeConfig(packet.bytes, packet.size, dto));
  packet.bytes[0] = 1; packet.bytes[19] = 0;
  TEST_ASSERT_EQUAL(Result::InvalidArgument, decodeConfig(packet.bytes, packet.size, dto));
  packet.bytes[19] = 127;
  TEST_ASSERT_EQUAL(Result::InvalidArgument, decodeConfig(packet.bytes, packet.size, dto));
  packet = encodeConfig(api.snapshot.match, api.snapshot.node); packet.bytes[34] = 'X';
  TEST_ASSERT_EQUAL(Result::InvalidArgument, decodeConfig(packet.bytes, packet.size, dto));
}
void test_mapping_reuses_models_and_rebuilds_topology() {
  FakeApplication api; const auto request = configRequest(api); ConfigDto dto;
  TEST_ASSERT_EQUAL(Result::Success, decodeConfig(request.payload, request.payload_size, dto));
  dto.mode = GameModeType::RUSH_OR_SECTOR; dto.active_node_count = 5;
  dto.capture_hold_ms = 1700; dto.superiority_hold_ms = 4500;
  MatchConfig next; config::node::NodeRuntimeConfig node;
  TEST_ASSERT_EQUAL(Result::Success, mapConfig(dto, api.snapshot.match, api.snapshot.node, next, node));
  TEST_ASSERT_EQUAL_UINT8(5, next.active_node_count);
  TEST_ASSERT_EQUAL_UINT8(1, findNodeDescriptor(next.topology, 2)->depends_on_node_id);
  TEST_ASSERT_EQUAL_UINT16(2, next.config_revision);
  TEST_ASSERT_EQUAL_UINT32(1700, node.capture_hold_ms);
  TEST_ASSERT_EQUAL_UINT32(433000000, node.lora_frequency_hz);
  TEST_ASSERT_EQUAL_UINT16(api.snapshot.match.initial_team_tickets, next.initial_team_tickets);
  TEST_ASSERT_EQUAL_UINT16(1, api.snapshot.match.config_revision);
}
void test_mapping_rejects_identity_revision_enums_and_timing() {
  FakeApplication api; const auto request = configRequest(api); ConfigDto dto;
  decodeConfig(request.payload, request.payload_size, dto);
  MatchConfig next; config::node::NodeRuntimeConfig node;
  dto.node_id = 2;
  TEST_ASSERT_EQUAL(Result::Unsupported, mapConfig(dto, api.snapshot.match, api.snapshot.node, next, node));
  dto.node_id = 1; dto.role = NodeRole::Organizer;
  TEST_ASSERT_EQUAL(Result::Unsupported, mapConfig(dto, api.snapshot.match, api.snapshot.node, next, node));
  dto.role = NodeRole::Point; dto.revision = 9;
  TEST_ASSERT_EQUAL(Result::Rejected, mapConfig(dto, api.snapshot.match, api.snapshot.node, next, node));
  dto.revision = 1; dto.mode = static_cast<GameModeType>(255);
  TEST_ASSERT_EQUAL(Result::InvalidArgument, mapConfig(dto, api.snapshot.match, api.snapshot.node, next, node));
  dto.mode = GameModeType::ESCALATION;
  for (uint8_t count : {uint8_t(0), uint8_t(constants::kMaxNetworkNodes + 1)}) {
    dto.active_node_count = count;
    TEST_ASSERT_EQUAL(Result::InvalidArgument, mapConfig(dto, api.snapshot.match, api.snapshot.node, next, node));
  }
  dto.active_node_count = 3;
  for (uint32_t ms : {uint32_t(0), uint32_t(99), uint32_t(3600001), UINT32_MAX}) {
    dto.capture_hold_ms = ms;
    TEST_ASSERT_EQUAL(Result::InvalidArgument, mapConfig(dto, api.snapshot.match, api.snapshot.node, next, node));
  }
}
void test_active_match_rejects_write_even_in_neutral_or_unlocked_mode() {
  FakeApplication api; auto request = configRequest(api);
  TEST_ASSERT_EQUAL(Result::ForbiddenState, executeBleRequest(api, request, false, 0));
  api.unlock(); api.context.match_active = true;
  TEST_ASSERT_EQUAL(Result::ForbiddenState, executeBleRequest(api, request, true, 0));
  TEST_ASSERT_EQUAL_UINT(0, api.apply_calls);
}
void test_maintenance_accepts_config_and_rechecks_current_policy() {
  FakeApplication api; api.unlock(); auto request = configRequest(api);
  request.payload[19] = 'Z';
  TEST_ASSERT_EQUAL(Result::Success, executeBleRequest(api, request, false, 0));
  TEST_ASSERT_EQUAL_UINT(1, api.apply_calls);
  TEST_ASSERT_EQUAL_STRING("ZLFA", api.snapshot.node.visible_name);
  TEST_ASSERT_EQUAL(Result::Rejected, executeBleRequest(api, request, false, 0)); // stale revision
  api.context.match_active = true;
  TEST_ASSERT_EQUAL(Result::ForbiddenState, executeBleRequest(api, request, false, 0));
}
void test_policy_physical_unlock_locks_and_security() {
  FakeApplication api; api.unlock();
  api.context.physically_unlocked = false;
  TEST_ASSERT_EQUAL(Result::ForbiddenState, canExecuteBleCommand(Command::SetConfig, api.context));
  api.unlock(); api.context.config_locked = true;
  TEST_ASSERT_EQUAL(Result::ForbiddenState, canExecuteBleCommand(Command::SetConfig, api.context));
  api.context.config_locked = false; api.context.organizer_present = true;
  TEST_ASSERT_EQUAL(Result::ForbiddenState, canExecuteBleCommand(Command::RunSelfTest, api.context));
  api.context.organizer_present = false; api.context.security_enabled = true;
  TEST_ASSERT_EQUAL(Result::Rejected, canExecuteBleCommand(Command::SetConfig, api.context));
  api.context.authenticated = true;
  TEST_ASSERT_EQUAL(Result::Success, canExecuteBleCommand(Command::SetConfig, api.context));
  api.context.config_writes_enabled = false;
  TEST_ASSERT_EQUAL(Result::Unsupported, canExecuteBleCommand(Command::SetConfig, api.context));
}
void test_reads_remain_available_during_match_and_diagnostics_flag() {
  FakeApplication api;
  for (Command command : {Command::GetStatus, Command::GetConfig, Command::GetDiagnostics, Command::RequestSnapshot})
    TEST_ASSERT_EQUAL(Result::Success, canExecuteBleCommand(command, api.context));
  api.context.diagnostics_enabled = false;
  TEST_ASSERT_EQUAL(Result::Unsupported, canExecuteBleCommand(Command::GetDiagnostics, api.context));
}
void test_typed_errors_are_preserved_and_actions_use_api() {
  FakeApplication api; api.unlock(); Request request; request.command = Command::RunSelfTest;
  api.action_result = Result::InternalError;
  TEST_ASSERT_EQUAL(Result::InternalError, executeBleRequest(api, request, false, 0));
  TEST_ASSERT_EQUAL_UINT(1, api.test_calls);
  request.command = Command::ClearErrors; api.action_result = Result::Success;
  TEST_ASSERT_EQUAL(Result::Success, executeBleRequest(api, request, false, 0));
  TEST_ASSERT_EQUAL_UINT(1, api.clear_calls);
  request.command = Command::RestartSubsystem;
  TEST_ASSERT_EQUAL(Result::Unsupported, executeBleRequest(api, request, false, 0));
  for (uint8_t result = 0; result <= 5; ++result) {
    const auto packet = encodeResponse(Command::SetConfig, 0x1234, static_cast<Result>(result));
    const uint8_t expected[] = {1,3,0x34,0x12,result};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, packet.bytes, sizeof(expected));
  }
}
void test_status_diagnostics_identity_and_remote_golden() {
  FakeApplication api; auto& s = api.snapshot;
  s.local.state = ControlState::RED_OWNED; s.local.owner = Team::Red;
  s.global.objective_availability[0] = ObjectiveAvailability::Disabled;
  s.global.global_quality = MatchStateQuality::Partial;
  s.global.superiority = GlobalSuperiorityState::Red; s.global.winner = Team::Red;
  s.network.local_transport_ready = true; s.network.distributed_enabled = true;
  s.access = AccessMode::Maintenance; s.self_test = SelfTestState::Running;
  s.errors = 0x1234; s.match.config_revision = 0x5678; s.local.capture_progress_percent = 100;
  const uint8_t expected[] = {1,1,1,4,2,2,1,2,2,2,1,1,2,1,0x34,0x12,0x78,0x56,100,0};
  auto packet = encodeStatus(s);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, packet.bytes, sizeof(expected));
  s.uptime_ms = 0x12345678; s.self_test_checks = 0x301;
  packet = encodeDiagnostics(s);
  TEST_ASSERT_EQUAL_UINT8(0x78, packet.bytes[4]); TEST_ASSERT_EQUAL_UINT8(0x12, packet.bytes[7]);
  TEST_ASSERT_EQUAL_UINT8(1, packet.bytes[11]); TEST_ASSERT_EQUAL_UINT8(3, packet.bytes[12]);
  TEST_ASSERT_EQUAL_UINT8(0, packet.bytes[13]);
  s.remote_count = constants::kMaxNetworkNodes;
  for (size_t i = 0; i < s.remote_count; ++i) { s.remotes[i].node_id = i + 1; s.remotes[i].health = NodeConnectivityState::Stale; }
  packet = encodeRemotes(s);
  TEST_ASSERT_EQUAL_UINT8(constants::kMaxNetworkNodes - 1, packet.bytes[1]);
  TEST_ASSERT_LESS_OR_EQUAL_UINT(20, packet.size);
  TEST_ASSERT_EQUAL_UINT8(2, packet.bytes[2]); TEST_ASSERT_EQUAL_UINT8(2, packet.bytes[3]);
  s.node.visible_name = "ABCDEFGHIJKLMNOP"; packet = encodeIdentity(s);
  TEST_ASSERT_EQUAL_UINT8(16, packet.bytes[10]);
  TEST_ASSERT_EQUAL(packet.size, 11 + packet.bytes[8] + packet.bytes[9] + packet.bytes[10]);
}
void test_runtime_timing_reaches_game_logic_through_application_boundary() {
  GameLogic game; game.begin(0); game.configureLocalTiming(1700, 1900);
  ButtonSnapshot buttons; buttons.blue_pressed = true; buttons.blue_edge_pressed = true;
  game.update(1, buttons);
  buttons.blue_edge_pressed = false; buttons.blue_held_ms = 1699;
  game.update(1700, buttons);
  TEST_ASSERT_EQUAL(ControlState::BLUE_CAPTURING, game.localStatus().state);
  buttons.blue_held_ms = 1700; game.update(1701, buttons);
  TEST_ASSERT_EQUAL(Team::Blue, game.localStatus().owner);
}
void test_native_manager_has_no_radio_stack() {
  BleManager manager; FakeApplication api;
  TEST_ASSERT_FALSE(manager.begin(1)); manager.update(api, 0);
  TEST_ASSERT_FALSE(manager.health().initialized);
  TEST_ASSERT_EQUAL_UINT(0, api.apply_calls);
}

void advanceApp(App& app, uint32_t until) {
  while (fake_arduino::now_ms < until) {
    fake_arduino::now_ms += 10;
    app.update();
  }
}
void unlockApp(App& app) {
  fake_arduino::pins[config::pinout::PIN_BUTTON_1].input = LOW;
  fake_arduino::pins[config::pinout::PIN_BUTTON_2].input = LOW;
  advanceApp(app, fake_arduino::now_ms + 1700);
  TEST_ASSERT_EQUAL(AccessMode::Config, app.bleAccessContext().mode);
  fake_arduino::pins[config::pinout::PIN_BUTTON_1].input = HIGH;
  fake_arduino::pins[config::pinout::PIN_BUTTON_2].input = HIGH;
  advanceApp(app, fake_arduino::now_ms + 160);
}
Request appConfigRequest(const App& app) {
  const auto s = app.bleSnapshot(fake_arduino::now_ms);
  const auto p = encodeConfig(s.match, s.node);
  Request request; request.command = Command::SetConfig; request.payload_size = p.size;
  memcpy(request.payload, p.bytes, p.size);
  return request;
}
void test_real_app_requires_physical_selector_and_keeps_accepted_config() {
  App app; app.begin(); advanceApp(app, 1300);
  Request request = appConfigRequest(app);
  TEST_ASSERT_EQUAL(Team::None, app.bleSnapshot(1300).local.owner);
  TEST_ASSERT_EQUAL(Result::ForbiddenState, executeBleRequest(app, request, false, 1300));
  request.command = Command::EnterMaintenance;
  TEST_ASSERT_EQUAL(Result::Unsupported, executeBleRequest(app, request, false, 1300));
  unlockApp(app); request = appConfigRequest(app);
  request.payload[3] = uint8_t(GameModeType::RUSH_OR_SECTOR);
  request.payload[11] = 0xa4; request.payload[12] = 0x06; // 1700 ms
  TEST_ASSERT_EQUAL(Result::Success, executeBleRequest(app, request, false, fake_arduino::now_ms));
  auto snapshot = app.bleSnapshot(fake_arduino::now_ms);
  TEST_ASSERT_EQUAL_UINT32(1700, snapshot.node.capture_hold_ms);
  TEST_ASSERT_EQUAL(GameModeType::RUSH_OR_SECTOR, snapshot.match.game_mode);
  // Three RED press/release gestures move selector to Confirm; BLUE confirms.
  for (unsigned i = 0; i < 3; ++i) {
    fake_arduino::pins[config::pinout::PIN_BUTTON_2].input = LOW;
    advanceApp(app, fake_arduino::now_ms + 160);
    fake_arduino::pins[config::pinout::PIN_BUTTON_2].input = HIGH;
    advanceApp(app, fake_arduino::now_ms + 160);
  }
  fake_arduino::pins[config::pinout::PIN_BUTTON_1].input = LOW;
  advanceApp(app, fake_arduino::now_ms + 160);
  TEST_ASSERT_EQUAL(AccessMode::Monitor, app.bleAccessContext().mode);
  snapshot = app.bleSnapshot(fake_arduino::now_ms);
  TEST_ASSERT_EQUAL(GameModeType::RUSH_OR_SECTOR, snapshot.match.game_mode);
  TEST_ASSERT_EQUAL_UINT32(1700, snapshot.node.capture_hold_ms);
  request = appConfigRequest(app);
  TEST_ASSERT_EQUAL(Result::ForbiddenState, executeBleRequest(app, request, false, fake_arduino::now_ms));
}
void test_real_app_selftest_returns_to_service_without_resetting_configuration() {
  App app; app.begin(); advanceApp(app, 1300); unlockApp(app);
  auto request = appConfigRequest(app);
  request.payload[19] = 'Z';
  TEST_ASSERT_EQUAL(Result::Success, executeBleRequest(app, request, false, fake_arduino::now_ms));
  const uint16_t revision = app.bleSnapshot(0).match.config_revision;
  request = Request{}; request.command = Command::RunSelfTest;
  TEST_ASSERT_EQUAL(Result::Success, executeBleRequest(app, request, false, fake_arduino::now_ms));
  TEST_ASSERT_EQUAL(SelfTestState::Running, app.bleSnapshot(0).self_test);
  request = appConfigRequest(app);
  TEST_ASSERT_EQUAL(Result::ForbiddenState, executeBleRequest(app, request, false, fake_arduino::now_ms));
  Serial.feed("0\n"); advanceApp(app, fake_arduino::now_ms + 20);
  TEST_ASSERT_EQUAL(SelfTestState::Completed, app.bleSnapshot(0).self_test);
  TEST_ASSERT_EQUAL(AccessMode::Config, app.bleAccessContext().mode);
  TEST_ASSERT_EQUAL_UINT16(revision, app.bleSnapshot(0).match.config_revision);
  TEST_ASSERT_EQUAL_STRING("ZLFA", app.bleSnapshot(0).node.visible_name);
}
int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_config_codec_golden_and_full_name);
  RUN_TEST(test_command_validation_lengths_versions_and_unknowns);
  RUN_TEST(test_config_validation_padding_ascii_version_and_bounds);
  RUN_TEST(test_mapping_reuses_models_and_rebuilds_topology);
  RUN_TEST(test_mapping_rejects_identity_revision_enums_and_timing);
  RUN_TEST(test_active_match_rejects_write_even_in_neutral_or_unlocked_mode);
  RUN_TEST(test_maintenance_accepts_config_and_rechecks_current_policy);
  RUN_TEST(test_policy_physical_unlock_locks_and_security);
  RUN_TEST(test_reads_remain_available_during_match_and_diagnostics_flag);
  RUN_TEST(test_typed_errors_are_preserved_and_actions_use_api);
  RUN_TEST(test_status_diagnostics_identity_and_remote_golden);
  RUN_TEST(test_runtime_timing_reaches_game_logic_through_application_boundary);
  RUN_TEST(test_native_manager_has_no_radio_stack);
  RUN_TEST(test_real_app_requires_physical_selector_and_keeps_accepted_config);
  RUN_TEST(test_real_app_selftest_returns_to_service_without_resetting_configuration);
  return UNITY_END();
}
