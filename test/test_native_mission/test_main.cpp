#include <Arduino.h>
#include <unity.h>

#include <string.h>

#include "config/mission_config.h"
#include "core/download_mission.h"
#include "core/game_mode_engine.h"
#include "core/local_mode_selector.h"
#include "core/match_config.h"
#include "core/protocol.h"
#include "hal/keypad_manager.h"
#include "ui/mission_input.h"
#include "ui/screen_mission.h"

using namespace iop;

void setUp() { fake_arduino::reset(); }
void tearDown() {
  TEST_ASSERT_FALSE(fake_arduino::invalid_access);
  TEST_ASSERT_FALSE(fake_arduino::unsafe_keypad_drive);
}

namespace {
void enter(MissionInput& input, DownloadMission& mission, const char* keys, uint32_t now) {
  while (*keys) input.onKey(*keys++, mission, now++);
}
void checkScreen(const MissionScreen& screen) {
  for (const auto& row : screen.rows) TEST_ASSERT_LESS_OR_EQUAL_UINT32(16, strlen(row));
}
}  // namespace

void test_pause_visit_other_point_and_resume_exact_remaining_time() {
  DownloadMission mission;
  TEST_ASSERT_TRUE(mission.begin(config::mission::kDemoMission));
  TEST_ASSERT_EQUAL(MissionStartResult::Started, mission.start("101", "1111", 100));
  mission.update(120100);
  TEST_ASSERT_TRUE(mission.pause(120100));
  TEST_ASSERT_EQUAL_UINT32(780000, mission.remainingMs(0));
  mission.update(420100);  // Viaje: ningun reloj avanza.
  TEST_ASSERT_EQUAL_UINT32(780000, mission.remainingMs(0));
  TEST_ASSERT_EQUAL(MissionStartResult::Started, mission.start("202", "2222", 420100));
  mission.update(480100);
  TEST_ASSERT_EQUAL(MissionStartResult::Resumed, mission.start("101", "1111", 480100));
  TEST_ASSERT_EQUAL(MissionPointState::Paused, mission.status().points[1].state);
  TEST_ASSERT_EQUAL_UINT32(840000, mission.remainingMs(1));
  TEST_ASSERT_FALSE(mission.update(1260099));
  TEST_ASSERT_EQUAL_UINT32(1, mission.remainingMs(0));
  TEST_ASSERT_TRUE(mission.update(1260100));
  TEST_ASSERT_EQUAL(MissionPointState::Complete, mission.status().points[0].state);
  TEST_ASSERT_EQUAL_UINT32(0, mission.remainingMs(0));
  TEST_ASSERT_EQUAL_UINT8(kNoMissionPoint, mission.status().active_point);
}

void test_invalid_credentials_do_not_switch_or_reset_active_download() {
  DownloadMission mission;
  mission.begin(config::mission::kDemoMission);
  mission.start("101", "1111", 0);
  TEST_ASSERT_EQUAL(MissionStartResult::InvalidCoordinates, mission.start("10", "1111", 1000));
  TEST_ASSERT_EQUAL(MissionStartResult::InvalidPassword, mission.start("202", "9999", 2000));
  TEST_ASSERT_EQUAL_UINT8(0, mission.status().active_point);
  TEST_ASSERT_EQUAL_UINT32(898000, mission.remainingMs(0));
  TEST_ASSERT_EQUAL(MissionStartResult::AlreadyRunning, mission.start("101", "1111", 3000));
  TEST_ASSERT_EQUAL_UINT32(897000, mission.remainingMs(0));
  TEST_ASSERT_EQUAL_UINT32(900000, mission.remainingMs(1));
}

void test_all_three_points_complete_once_and_reset_only_at_begin() {
  DownloadMission mission;
  mission.begin(config::mission::kDemoMission);
  uint32_t now = 0;
  for (uint8_t i = 0; i < 3; ++i) {
    const auto& point = config::mission::kDemoMission.points[i];
    TEST_ASSERT_EQUAL(MissionStartResult::Started, mission.start(point.coordinates, point.password, now));
    now += 900000;
    TEST_ASSERT_TRUE(mission.update(now));
    TEST_ASSERT_EQUAL_UINT8(i + 1, mission.completedCount());
    TEST_ASSERT_EQUAL(MissionStartResult::AlreadyComplete,
                      mission.start(point.coordinates, point.password, now));
  }
  TEST_ASSERT_TRUE(mission.allComplete());
  TEST_ASSERT_FALSE(mission.update(now + 1000000));
  mission.begin(config::mission::kDemoMission);  // Reinicio: solo RAM, sin persistencia.
  TEST_ASSERT_FALSE(mission.allComplete());
  TEST_ASSERT_EQUAL_UINT8(0, mission.completedCount());
  TEST_ASSERT_EQUAL_UINT32(900000, mission.remainingMs(0));
}

void test_timer_handles_millis_wrap_and_delayed_update_without_overflow() {
  DownloadMission mission;
  mission.begin(config::mission::kDemoMission);
  const uint32_t start = UINT32_MAX - 2000U;
  mission.start("101", "1111", start);
  mission.update(start + 5000U);
  TEST_ASSERT_EQUAL_UINT32(895000, mission.remainingMs(0));
  mission.pause(start + 6000U);
  TEST_ASSERT_EQUAL_UINT32(894000, mission.remainingMs(0));
  mission.start("101", "1111", 100000);
  TEST_ASSERT_TRUE(mission.update(2000000));
  TEST_ASSERT_EQUAL_UINT32(0, mission.remainingMs(0));
  TEST_ASSERT_FALSE(mission.update(UINT32_MAX));
}

void test_rejects_invalid_and_duplicate_configuration_and_keeps_leading_zeros() {
  DownloadMission mission;
  DownloadMissionConfig config = config::mission::kDemoMission;
  config.point_count = 0;
  TEST_ASSERT_FALSE(mission.begin(config));
  config = config::mission::kDemoMission;
  config.point_count = kMaxMissionPoints + 1;
  TEST_ASSERT_FALSE(mission.begin(config));
  config = config::mission::kDemoMission;
  config.download_duration_ms = 0;
  TEST_ASSERT_FALSE(mission.begin(config));
  config = config::mission::kDemoMission;
  strcpy(config.points[1].coordinates, config.points[0].coordinates);
  TEST_ASSERT_FALSE(mission.begin(config));
  config = config::mission::kDemoMission;
  memset(config.points[0].coordinates, '1', sizeof(config.points[0].coordinates));
  TEST_ASSERT_FALSE(mission.begin(config));
  config = config::mission::kDemoMission;
  strcpy(config.points[0].coordinates, "00101");
  strcpy(config.points[0].password, "0011");
  TEST_ASSERT_TRUE(mission.begin(config));
  TEST_ASSERT_EQUAL(MissionStartResult::InvalidCoordinates, mission.start("101", "0011", 0));
  TEST_ASSERT_EQUAL(MissionStartResult::InvalidPassword, mission.start("00101", "11", 0));
  TEST_ASSERT_EQUAL(MissionStartResult::Started, mission.start("00101", "0011", 0));
  TEST_ASSERT_EQUAL_UINT32(0, mission.remainingMs(kNoMissionPoint));
}

void test_keypad_form_masks_password_handles_retry_and_backspace() {
  DownloadMission mission;
  MissionInput input;
  mission.begin(config::mission::kDemoMission);
  input.begin();
  enter(input, mission, "10#", 0);
  TEST_ASSERT_EQUAL(MissionNotice::InvalidCoordinates, input.notice());
  enter(input, mission, "1#1114*1", 100);
  TEST_ASSERT_EQUAL(MissionInputStage::Password, input.stage());
  MissionScreen screen;
  buildMissionScreen(mission, input, true, 200, screen);
  TEST_ASSERT_EQUAL_STRING("****", screen.rows[6]);
  for (const auto& row : screen.rows) TEST_ASSERT_NULL(strstr(row, "1111"));
  checkScreen(screen);
  input.onKey('#', mission, 201);
  TEST_ASSERT_EQUAL_UINT8(0, mission.status().active_point);
  input.onKey('#', mission, 1201);  // Otro punto: pausa antes de pedir credenciales.
  TEST_ASSERT_EQUAL(MissionPointState::Paused, mission.status().points[0].state);
  enter(input, mission, "202#0000#", 1300);
  TEST_ASSERT_EQUAL(MissionNotice::InvalidPassword, input.notice());
  TEST_ASSERT_EQUAL_UINT8(0, input.inputLength());
  TEST_ASSERT_EQUAL_UINT8(kNoMissionPoint, mission.status().active_point);
  enter(input, mission, "2222#", 1400);
  TEST_ASSERT_EQUAL_UINT8(1, mission.status().active_point);
  TEST_ASSERT_EQUAL_UINT32(899000, mission.remainingMs(0));
  input.onKey('*', mission, 2404);
  TEST_ASSERT_EQUAL(MissionPointState::Paused, mission.status().points[1].state);
}

void test_input_bounds_navigation_and_persistent_three_point_screen() {
  DownloadMission mission;
  MissionInput input;
  mission.begin(config::mission::kDemoMission);
  input.begin();
  enter(input, mission, "999999999999999999999", 0);
  TEST_ASSERT_EQUAL_UINT8(kMissionCoordinateLength, input.inputLength());
  TEST_ASSERT_EQUAL(MissionNotice::InputFull, input.notice());
  MissionScreen screen;
  buildMissionScreen(mission, input, false, 100, screen);
  checkScreen(screen);
  for (uint8_t i = 0; i < 3; ++i) TEST_ASSERT_NOT_NULL(strstr(screen.rows[i + 1], "PEND 15:00"));
  input.cancel(mission, 200);
  enter(input, mission, "303#3333333333333", 300);
  TEST_ASSERT_EQUAL_UINT8(kMissionPasswordLength, input.inputLength());
  TEST_ASSERT_EQUAL(MissionNotice::InputFull, input.notice());
  for (uint8_t i = 0; i < kMissionPasswordLength; ++i) input.onKey('*', mission, 500 + i);
  input.onKey('*', mission, 600);
  TEST_ASSERT_EQUAL(MissionInputStage::Coordinates, input.stage());
  TEST_ASSERT_EQUAL_STRING("303", input.coordinates());
  enter(input, mission, "***", 700);
  input.onKey('*', mission, 800);
  TEST_ASSERT_EQUAL(MissionInputStage::Overview, input.stage());
}

void test_more_than_three_destinations_are_paginated_not_network_nodes() {
  DownloadMissionConfig config = config::mission::kDemoMission;
  config.point_count = 4;
  strcpy(config.points[3].coordinates, "404");
  strcpy(config.points[3].password, "4444");
  DownloadMission mission;
  MissionInput input;
  TEST_ASSERT_TRUE(mission.begin(config));
  TEST_ASSERT_EQUAL(MissionStartResult::Started, mission.start("404", "4444", 0));
  mission.update(1001);
  MissionScreen screen;
  buildMissionScreen(mission, input, true, 4000, screen);
  TEST_ASSERT_NOT_NULL(strstr(screen.rows[1], "P4 DESC 14:59"));
  TEST_ASSERT_EQUAL_STRING("", screen.rows[2]);
  checkScreen(screen);
}

void test_real_keypad_scanner_starts_and_pauses_mission_without_capture_keys() {
  DownloadMission mission;
  MissionInput input;
  KeypadManager keypad;
  mission.begin(config::mission::kDemoMission);
  keypad.begin();
  uint32_t now = 0;
  const char* keys = "101#1111#";
  const char map[4][3] = {{'1','2','3'}, {'4','5','6'}, {'7','8','9'}, {'*','0','#'}};
  auto advance = [&](uint32_t duration) {
    for (uint32_t ms = 0; ms < duration; ms += 5) {
      now += 5;
      fake_arduino::now_ms = now;
      keypad.update(now);
      KeypadEvent event{};
      while (keypad.popEvent(event)) {
        if (event.type == KeypadEventType::Pressed) input.onKey(event.key, mission, now);
      }
      mission.update(now);
    }
  };
  for (; *keys; ++keys) {
    for (uint8_t r = 0; r < 4; ++r) for (uint8_t c = 0; c < 3; ++c) {
      if (map[r][c] == *keys) fake_arduino::keys[r][c] = true;
    }
    advance(100);
    for (auto& row : fake_arduino::keys) for (auto& key : row) key = false;
    advance(100);
  }
  TEST_ASSERT_EQUAL_UINT8(0, mission.status().active_point);
  advance(5000);
  fake_arduino::keys[3][0] = true;
  advance(100);
  TEST_ASSERT_EQUAL_UINT8(kNoMissionPoint, mission.status().active_point);
  TEST_ASSERT_EQUAL(MissionPointState::Paused, mission.status().points[0].state);
}

void test_screen_reports_completion_when_one_download_finishes() {
  DownloadMission mission;
  MissionInput input;
  mission.begin(config::mission::kDemoMission);
  enter(input, mission, "101#1111#", 0);
  TEST_ASSERT_TRUE(mission.update(900008));
  MissionScreen screen;
  buildMissionScreen(mission, input, true, 900008, screen);
  TEST_ASSERT_NOT_NULL(strstr(screen.rows[1], "LIST 00:00"));
  TEST_ASSERT_NOT_NULL(strstr(screen.rows[2], "PEND 15:00"));
  TEST_ASSERT_EQUAL_STRING("PUNTO COMPLETO", screen.rows[4]);
  enter(input, mission, "202#2222#", 900009);
  mission.update(1800017);
  enter(input, mission, "303#3333#", 1800018);
  mission.update(2700026);
  buildMissionScreen(mission, input, true, 2700026, screen);
  TEST_ASSERT_EQUAL_STRING("MISION COMPLETA", screen.rows[4]);
  checkScreen(screen);
}

void test_mission_mode_selector_topology_and_radio_packet_compatibility() {
  MatchConfig config;
  buildDefaultMatchConfig(config, 1, NodeRole::Point);
  setGameMode(config, GameModeType::RUSH_OR_SECTOR);
  LocalModeSelector selector;
  selector.begin(true);
  selector.open(config, 0);
  ButtonSnapshot button;
  button.blue_edge_pressed = true;
  selector.update(1, button);
  TEST_ASSERT_EQUAL(GameModeType::DATA_DOWNLOAD, selector.workingConfig().game_mode);
  button = ButtonSnapshot{};
  button.red_edge_pressed = true;
  selector.update(2, button);
  TEST_ASSERT_EQUAL(ModeSelectionField::LocalNodeId, selector.state().field);
  selector.update(3, button);
  button = ButtonSnapshot{};
  button.blue_edge_pressed = true;
  selector.update(4, button);
  TEST_ASSERT_TRUE(selector.consumeConfirmedConfig(config));
  TEST_ASSERT_FALSE(findNodeDescriptor(config.topology, 1)->capturable);
  TEST_ASSERT_FALSE(findNodeDescriptor(config.topology, 1)->contributes_to_superiority);
  LocalNodeStatus local;
  local.node_id = 1;
  GameModeEngine engine;
  engine.begin(config, 1, 0);
  engine.update(config, local, nullptr, 0, 1000);
  TEST_ASSERT_FALSE(engine.state().local_node_capturable);
  TEST_ASSERT_EQUAL(Team::None, engine.state().winner);
  const StatePacket packet = makeStatePacket(local, MessageType::HEARTBEAT, 1, 1000, &config);
  TEST_ASSERT_TRUE(validatePacket(packet));
  TEST_ASSERT_EQUAL_UINT32(27, sizeof(packet));
  TEST_ASSERT_FALSE(matchFlagSet(packet.match_flags, kMatchFlagLocalNodeEnabled));
  RemoteNodeStatus organizer{};
  organizer.node_id = 4;
  organizer.role = NodeRole::Organizer;
  organizer.ever_seen = true;
  organizer.health = NodeConnectivityState::Fresh;
  organizer.advertised_game_mode = GameModeType::DATA_DOWNLOAD;
  organizer.advertised_active_node_count = config.active_node_count;
  organizer.config_revision = config.config_revision;
  engine.update(config, local, &organizer, 1, 2000);
  TEST_ASSERT_TRUE(engine.state().organizer_present);
  config.organizer_present = engine.state().organizer_present;
  selector.open(config, 2000);
  TEST_ASSERT_FALSE(selector.active());
  organizer.health = NodeConnectivityState::Offline;
  engine.update(config, local, &organizer, 1, 4000);
  TEST_ASSERT_FALSE(engine.state().organizer_present);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_pause_visit_other_point_and_resume_exact_remaining_time);
  RUN_TEST(test_invalid_credentials_do_not_switch_or_reset_active_download);
  RUN_TEST(test_all_three_points_complete_once_and_reset_only_at_begin);
  RUN_TEST(test_timer_handles_millis_wrap_and_delayed_update_without_overflow);
  RUN_TEST(test_rejects_invalid_and_duplicate_configuration_and_keeps_leading_zeros);
  RUN_TEST(test_keypad_form_masks_password_handles_retry_and_backspace);
  RUN_TEST(test_input_bounds_navigation_and_persistent_three_point_screen);
  RUN_TEST(test_more_than_three_destinations_are_paginated_not_network_nodes);
  RUN_TEST(test_real_keypad_scanner_starts_and_pauses_mission_without_capture_keys);
  RUN_TEST(test_screen_reports_completion_when_one_download_finishes);
  RUN_TEST(test_mission_mode_selector_topology_and_radio_packet_compatibility);
  return UNITY_END();
}
