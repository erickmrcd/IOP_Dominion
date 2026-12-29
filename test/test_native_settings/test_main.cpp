#include <Arduino.h>
#include <ArduinoJson.h>
#include <unity.h>
#include <string.h>
#include "config/mission_config.h"

#include "core/bluetooth_access.h"
#include "core/bluetooth_protocol.h"
#include "core/game_logic.h"
#include "core/line_framer.h"

using namespace iop;

void setUp() { fake_arduino::reset(); }
void tearDown() {}

namespace {
// Fixture DEMO para el contrato de persistencia; defaults de campo se prueban aparte.
RuntimeSettings defaults() {
  RuntimeSettings value;
  buildDefaultRuntimeSettings(value);
  value.mission = config::mission::kDemoMission;
  return value;
}
char frame[config::bluetooth::kMaxFrameBytes + 1];
void setFrame(const RuntimeSettings& settings, uint16_t revision = 1) {
  char stored[sizeof(frame)];
  TEST_ASSERT_TRUE(encodeStoredSettings(settings, stored, sizeof(stored)) > 0);
  StaticJsonDocument<4096> doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, stored));
  doc["id"] = 42;
  doc["op"] = "set";
  doc["base_revision"] = revision;
  serializeJson(doc, frame, sizeof(frame));
}
}

void test_persistent_settings_roundtrip_preserves_credentials_parameters_and_revision() {
  auto settings = defaults();
  settings.mode = GameModeType::DATA_DOWNLOAD;
  settings.revision = 19;
  settings.local.capture_hold_ms = 1250;
  strcpy(settings.mission.points[0].coordinates, "000101");
  strcpy(settings.admin_pin, "12345678");
  TEST_ASSERT_TRUE(encodeStoredSettings(settings, frame, sizeof(frame)) > 0);
  auto restored = defaults();
  TEST_ASSERT_TRUE(decodeStoredSettings(frame, restored));
  TEST_ASSERT_EQUAL_UINT16(19, restored.revision);
  TEST_ASSERT_EQUAL_UINT32(1250, restored.local.capture_hold_ms);
  TEST_ASSERT_EQUAL_STRING("000101", restored.mission.points[0].coordinates);
  TEST_ASSERT_EQUAL_STRING("12345678", restored.admin_pin);
  DownloadMission mission;
  mission.begin(restored.mission);
  TEST_ASSERT_EQUAL_UINT32(900000, mission.remainingMs(0));
}

void test_invalid_or_new_schema_storage_leaves_existing_configuration_untouched() {
  auto settings = defaults();
  strcpy(frame, "{\"v\":2,\"config\":{}}");
  TEST_ASSERT_FALSE(decodeStoredSettings(frame, settings));
  TEST_ASSERT_EQUAL_STRING("101", settings.mission.points[0].coordinates);
  strcpy(frame, "{\"v\":1,\"revision\":3,\"config\":{\"admin_pin\":\"123456\"}}");
  TEST_ASSERT_FALSE(decodeStoredSettings(frame, settings));
  TEST_ASSERT_EQUAL_UINT16(1, settings.revision);
}

void test_set_decoding_is_atomic_and_preserves_pin_when_not_changed() {
  auto settings = defaults();
  auto next = settings;
  next.mode = GameModeType::DATA_DOWNLOAD;
  next.local.capture_hold_ms = 500;
  setFrame(next, 7);
  StaticJsonDocument<4096> doc;
  deserializeJson(doc, static_cast<const char*>(frame));
  doc["config"].remove("admin_pin");
  serializeJson(doc, frame, sizeof(frame));
  BluetoothCommand command;
  TEST_ASSERT_NULL(decodeBluetoothCommand(frame, settings, command));
  TEST_ASSERT_EQUAL(BluetoothOperation::Set, command.operation);
  TEST_ASSERT_EQUAL_UINT16(7, command.base_revision);
  TEST_ASSERT_EQUAL_UINT32(500, command.settings.local.capture_hold_ms);
  TEST_ASSERT_EQUAL_STRING(settings.admin_pin, command.settings.admin_pin);
  TEST_ASSERT_EQUAL_UINT32(8000, settings.local.capture_hold_ms);
}

void test_set_rejects_overflow_numeric_strings_zero_durations_and_duplicate_points() {
  const auto settings = defaults();
  auto validateMutation = [&](const char* key, const char* value) {
    setFrame(settings);
    StaticJsonDocument<4096> doc;
    deserializeJson(doc, static_cast<const char*>(frame));
    doc["config"][key] = serialized(value);
    serializeJson(doc, frame, sizeof(frame));
    BluetoothCommand command;
    TEST_ASSERT_NOT_NULL(decodeBluetoothCommand(frame, settings, command));
  };
  validateMutation("tokens", "65536");
  validateMutation("capture_ms", "0");
  validateMutation("capture_ms", "\"500\"");
  validateMutation("capture_ms", "true");
  validateMutation("active_nodes", "256");
  validateMutation("warning_ms", "40000");
  validateMutation("mode", "0");
  validateMutation("admin_pin", "\"123\"");
  auto duplicate = settings;
  strcpy(duplicate.mission.points[1].coordinates, "101");
  setFrame(duplicate);
  BluetoothCommand command;
  TEST_ASSERT_NOT_NULL(decodeBluetoothCommand(frame, settings, command));
}

void test_protocol_requires_version_identifier_and_known_operation() {
  auto settings = defaults();
  BluetoothCommand command;
  strcpy(frame, "{\"v\":9,\"id\":1,\"op\":\"get\"}");
  TEST_ASSERT_EQUAL_STRING("VERSION", decodeBluetoothCommand(frame, settings, command));
  strcpy(frame, "{\"v\":1,\"op\":\"get\"}");
  TEST_ASSERT_EQUAL_STRING("ID", decodeBluetoothCommand(frame, settings, command));
  strcpy(frame, "{\"v\":1,\"id\":1,\"op\":\"flash\"}");
  TEST_ASSERT_EQUAL_STRING("OPERATION", decodeBluetoothCommand(frame, settings, command));
  strcpy(frame, "{\"v\":1,\"id\":1,\"op\":\"pause\"}");
  TEST_ASSERT_NULL(decodeBluetoothCommand(frame, settings, command));
  TEST_ASSERT_EQUAL(BluetoothOperation::Pause, command.operation);
  strcpy(frame, R"({"v":1,"id":2,"op":"ota_write","offset":0,"data":"AQID"})");
  TEST_ASSERT_NULL(decodeBluetoothCommand(frame, settings, command));
  TEST_ASSERT_EQUAL(BluetoothOperation::OtaWrite, command.operation);
  TEST_ASSERT_EQUAL_STRING("AQID", command.data);
  strcpy(frame, R"({"v":1,"id":3,"op":"ota_write","offset":-1,"data":"AQID"})");
  TEST_ASSERT_EQUAL_STRING("OTA_CHUNK", decodeBluetoothCommand(frame, settings, command));
}

void test_conquest_provisioning_validates_config_and_redacts_key() {
  const auto settings = defaults();
  BluetoothCommand command{};
  const char* key = "0b0102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f";
  snprintf(frame, sizeof(frame),
           R"({"v":1,"id":1,"op":"conquest_start","match_id":4294967295,"interval_ms":18000,"match_key":"%s"})",
           key);
  TEST_ASSERT_NULL(decodeBluetoothCommand(frame, settings, command));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(BluetoothOperation::ConquestStart),
                        static_cast<int>(command.operation));
  TEST_ASSERT_EQUAL_UINT32(UINT32_MAX, command.conquest.match_id);
  TEST_ASSERT_EQUAL_UINT8(0x0b, command.conquest.key[0]);
  TEST_ASSERT_EQUAL_UINT8(0x1f, command.conquest.key[31]);
  ConquestRecord record{};
  record.config = command.conquest;
  LocalRelay conquest;
  conquest.restore(record);
  BluetoothSnapshot snapshot{};
  snapshot.conquest = &conquest;
  snapshot.mode = GameModeType::LOCAL_RELAY;
  TEST_ASSERT_GREATER_THAN(0, encodeBluetoothReply(frame, sizeof(frame), command, nullptr,
                                                  nullptr, &snapshot));
  TEST_ASSERT_NULL(strstr(frame, key));
  TEST_ASSERT_NULL(strstr(frame, "match_key"));
  TEST_ASSERT_NOT_NULL(strstr(frame, "\"conquest_match\":4294967295"));
  TEST_ASSERT_NOT_NULL(strstr(frame, "\"blue_points\":100"));
  strcpy(frame, R"({"v":1,"id":2,"op":"conquest_start","match_id":1,"interval_ms":18000,"match_key":"ABCDEF"})");
  TEST_ASSERT_EQUAL_STRING("CONQUEST_CONFIG", decodeBluetoothCommand(frame, settings, command));
}

void test_get_snapshot_covers_eight_points_masks_admin_pin_and_fits_frame() {
  auto settings = defaults();
  settings.mission.point_count = kMaxMissionPoints;
  for (uint8_t i = 0; i < kMaxMissionPoints; ++i) {
    snprintf(settings.mission.points[i].coordinates, 21, "000000000000000000%02u", i);
    strcpy(settings.mission.points[i].password, "123456789012");
    snprintf(settings.mission.points[i].name, 17, "Centro de mando%u", i);
  }
  DownloadMission mission;
  TEST_ASSERT_TRUE(mission.begin(settings.mission));
  mission.start(settings.mission.points[0].coordinates, settings.mission.points[0].password, 0);
  mission.update(1000);
  BluetoothCommand command;
  command.id = 9;
  command.operation = BluetoothOperation::Get;
  BluetoothSnapshot snapshot;
  snapshot.node_id = 1;
  snapshot.revision = 5;
  snapshot.mission = &mission;
  const auto length = encodeBluetoothReply(frame, sizeof(frame), command, nullptr, &settings, &snapshot);
  TEST_ASSERT_TRUE(length > 0 && length <= config::bluetooth::kMaxFrameBytes);
  TEST_ASSERT_NULL(strstr(frame, "admin_pin"));
  StaticJsonDocument<4096> doc;
  // Igual que el codec del ESP32: leer del buffer mutable sin duplicar todas las cadenas.
  const auto parse_error = deserializeJson(doc, frame);
  TEST_ASSERT_FALSE_MESSAGE(parse_error, parse_error.c_str());
  TEST_ASSERT_EQUAL_UINT32(8, doc["status"]["points"].size());
  TEST_ASSERT_EQUAL_UINT32(899000, doc["status"]["points"][0]["remaining_ms"].as<uint32_t>());
  char small[10];
  TEST_ASSERT_EQUAL_UINT32(0, encodeBluetoothReply(small, sizeof(small), command, nullptr, &settings, &snapshot));
  TEST_ASSERT_EQUAL_STRING("", small);
}

void test_fragmented_crlf_frames_and_overflow_discard_entire_command() {
  LineFramer reader;
  const char* first = "{\"v\":1,\"id\":1,\"op\":\"get\"}\r\n";
  uint32_t now = 0;
  for (; *first; ++first) {
    const bool ready = reader.push(*first, now++);
    if (*first == '\n') TEST_ASSERT_TRUE(ready);
    else TEST_ASSERT_FALSE(ready);
  }
  TEST_ASSERT_NOT_NULL(strstr(reader.data(), "get"));
  reader.reset();
  for (size_t i = 0; i <= config::bluetooth::kMaxFrameBytes; ++i) reader.push('x', now++);
  TEST_ASSERT_TRUE(reader.push('\n', now++));
  TEST_ASSERT_TRUE(reader.overflowed());
  reader.reset();
  reader.push('{', now);
  reader.expire(now + 5000);
  TEST_ASSERT_FALSE(reader.push('}', now + 5001));
  TEST_ASSERT_TRUE(reader.push('\n', now + 5002));
  TEST_ASSERT_TRUE(reader.overflowed());
}

void test_bluetooth_snapshot_identifies_selected_army_and_its_own_progress() {
  auto settings = defaults();
  DownloadMission mission;
  TEST_ASSERT_TRUE(mission.begin(settings.mission));
  mission.start("101", "1111", 0);
  mission.selectArmy(MissionArmy::ESP, 1000);
  mission.start("202", "2222", 1000);
  mission.update(3000);
  BluetoothCommand command;
  command.id = 1;
  command.operation = BluetoothOperation::Get;
  BluetoothSnapshot snapshot;
  snapshot.mission = &mission;
  TEST_ASSERT_TRUE(encodeBluetoothReply(frame, sizeof(frame), command, nullptr,
                                       &settings, &snapshot) > 0);
  StaticJsonDocument<4096> doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, static_cast<const char*>(frame)));
  TEST_ASSERT_EQUAL_STRING("ESP", doc["status"]["army"].as<const char*>());
  TEST_ASSERT_EQUAL_INT(1, doc["status"]["active_point"].as<int>());
  TEST_ASSERT_EQUAL_UINT32(900000, doc["status"]["points"][0]["remaining_ms"].as<uint32_t>());
  TEST_ASSERT_EQUAL_UINT32(898000, doc["status"]["points"][1]["remaining_ms"].as<uint32_t>());
  mission.selectArmy(MissionArmy::USA, 3000);
  TEST_ASSERT_TRUE(encodeBluetoothReply(frame, sizeof(frame), command, nullptr,
                                       &settings, &snapshot) > 0);
  TEST_ASSERT_FALSE(deserializeJson(doc, static_cast<const char*>(frame)));
  TEST_ASSERT_EQUAL_STRING("USA", doc["status"]["army"].as<const char*>());
  TEST_ASSERT_EQUAL_INT(-1, doc["status"]["active_point"].as<int>());
  TEST_ASSERT_EQUAL_UINT32(899000, doc["status"]["points"][0]["remaining_ms"].as<uint32_t>());
}

void test_access_requires_pin_reauth_after_disconnect_and_limits_attempts_across_connections() {
  auto settings = defaults();
  BluetoothAccess access;
  TEST_ASSERT_FALSE(access.authenticated());
  for (uint8_t i = 0; i < 5; ++i) {
    TEST_ASSERT_EQUAL_STRING("AUTH", access.authenticate("000000", settings, i));
    access.disconnect();
  }
  TEST_ASSERT_EQUAL_STRING("RATE_LIMIT", access.authenticate(settings.admin_pin, settings, 100));
  TEST_ASSERT_NULL(access.authenticate(settings.admin_pin, settings, 30004));
  TEST_ASSERT_TRUE(access.authenticated());
  access.disconnect();
  TEST_ASSERT_FALSE(access.authenticated());
  TEST_ASSERT_NULL(access.authenticate(settings.admin_pin, settings, 30005));
}

void test_mutations_require_paused_mission_released_controls_and_no_organizer_lock() {
  TEST_ASSERT_EQUAL_STRING("BUSY", configurationEditError(false, false, false, ControlState::NEUTRAL_IDLE, true));
  TEST_ASSERT_EQUAL_STRING("BUSY", configurationEditError(false, false, true, ControlState::NEUTRAL_IDLE, false));
  TEST_ASSERT_EQUAL_STRING("BUSY", configurationEditError(false, false, false, ControlState::BLUE_CAPTURING, false));
  TEST_ASSERT_EQUAL_STRING("LOCKED", configurationEditError(false, true, false, ControlState::NEUTRAL_IDLE, false));
  TEST_ASSERT_EQUAL_STRING("LOCAL_MENU", configurationEditError(true, false, false, ControlState::NEUTRAL_IDLE, false));
  TEST_ASSERT_NULL(configurationEditError(false, false, false, ControlState::RED_OWNED, false));
}

void test_gameplay_uses_runtime_capture_neutralize_and_token_parameters() {
  GameLogic game;
  const LocalGameParameters parameters{500, 300, 200, 3};
  game.begin(0, parameters);
  ButtonSnapshot blue;
  blue.blue_pressed = blue.blue_edge_pressed = true;
  game.update(1, blue);
  blue.blue_edge_pressed = false;
  blue.blue_held_ms = 499;
  game.update(500, blue);
  TEST_ASSERT_EQUAL(ControlState::BLUE_CAPTURING, game.localStatus().state);
  blue.blue_held_ms = 500;
  game.update(501, blue);
  TEST_ASSERT_EQUAL(ControlState::SIGNALING_CAPTURE_COMPLETE, game.localStatus().state);
  TEST_ASSERT_EQUAL_UINT16(3, game.localStatus().token_count);
  game.update(701, blue);
  TEST_ASSERT_EQUAL_UINT16(2, game.localStatus().token_count);
  game.update(2401, ButtonSnapshot{});
  TEST_ASSERT_EQUAL(ControlState::BLUE_OWNED, game.localStatus().state);
  ButtonSnapshot red;
  red.red_pressed = red.red_edge_pressed = true;
  game.update(2402, red);
  red.red_edge_pressed = false;
  red.red_held_ms = 300;
  game.update(2702, red);
  TEST_ASSERT_EQUAL(ControlState::NEUTRAL_IDLE, game.localStatus().state);
  const uint32_t tick = game.localStatus().logical_tick;
  game.begin(3000, parameters);
  TEST_ASSERT_TRUE(game.localStatus().logical_tick > tick);
  TEST_ASSERT_EQUAL_UINT16(3, game.localStatus().token_count);
}

void test_unit_names_persist_and_legacy_nvs_gets_safe_defaults() {
  auto settings = defaults();
  strcpy(settings.mission.army_names[0], "USOCOM ALFA");
  strcpy(settings.mission.army_names[1], "MOE BRAVO");
  TEST_ASSERT_TRUE(encodeStoredSettings(settings, frame, sizeof(frame)) > 0);
  auto restored = defaults();
  TEST_ASSERT_TRUE(decodeStoredSettings(frame, restored));
  TEST_ASSERT_EQUAL_STRING("USOCOM ALFA", restored.mission.army_names[0]);
  TEST_ASSERT_EQUAL_STRING("MOE BRAVO", restored.mission.army_names[1]);
  TEST_ASSERT_TRUE(encodeStoredSettings(settings, frame, sizeof(frame)) > 0);
  StaticJsonDocument<4096> doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, static_cast<const char*>(frame)));
  doc["config"]["mission"].remove("army_names");
  serializeJson(doc, frame, sizeof(frame));
  TEST_ASSERT_TRUE(decodeStoredSettings(frame, restored));
  TEST_ASSERT_EQUAL_STRING("USOCOM", restored.mission.army_names[0]);
  TEST_ASSERT_EQUAL_STRING("MOE", restored.mission.army_names[1]);
}

void test_invalid_names_and_army_commands_are_rejected_atomically() {
  auto settings = defaults();
  strcpy(settings.mission.army_names[0], "   ");
  TEST_ASSERT_NOT_NULL(validateRuntimeSettings(settings));
  strcpy(settings.mission.army_names[0], "<BAD>");
  TEST_ASSERT_NOT_NULL(validateRuntimeSettings(settings));
  settings = defaults();
  setFrame(settings);
  StaticJsonDocument<4096> doc;
  deserializeJson(doc, static_cast<const char*>(frame));
  doc["config"]["mission"]["army_names"][0] = "12345678901234567";
  serializeJson(doc, frame, sizeof(frame));
  BluetoothCommand command;
  TEST_ASSERT_EQUAL_STRING("CONFIG", decodeBluetoothCommand(frame, settings, command));
  strcpy(frame, "{\"v\":1,\"id\":1,\"op\":\"select_army\",\"army\":\"ESP\"}");
  TEST_ASSERT_NULL(decodeBluetoothCommand(frame, settings, command));
  TEST_ASSERT_EQUAL(BluetoothOperation::SelectArmy, command.operation);
  TEST_ASSERT_EQUAL(MissionArmy::ESP, command.army);
  strcpy(frame, "{\"v\":1,\"id\":1,\"op\":\"select_army\",\"army\":\"OTHER\"}");
  TEST_ASSERT_EQUAL_STRING("ARMY", decodeBluetoothCommand(frame, settings, command));
  strcpy(frame, "{\"v\":1,\"id\":1,\"op\":\"status\"}");
  TEST_ASSERT_NULL(decodeBluetoothCommand(frame, settings, command));
  TEST_ASSERT_EQUAL(BluetoothOperation::Status, command.operation);
}

void test_live_status_covers_both_armies_eight_points_and_has_no_credentials() {
  auto settings = defaults();
  settings.mission.point_count = kMaxMissionPoints;
  strcpy(settings.mission.army_names[0], "USOCOM-ALFA-1234");
  strcpy(settings.mission.army_names[1], "MOE-BRAVO-12345");
  for (uint8_t i = 0; i < kMaxMissionPoints; ++i) {
    snprintf(settings.mission.points[i].coordinates, 21, "000000000000000000%02u", i);
    strcpy(settings.mission.points[i].password, "123456789012");
    snprintf(settings.mission.points[i].name, 17, "Centro de mando%u", i);
  }
  DownloadMission mission;
  TEST_ASSERT_TRUE(mission.begin(settings.mission));
  mission.start(settings.mission.points[7].coordinates, settings.mission.points[7].password, 0);
  mission.selectArmy(MissionArmy::ESP, 450000);
  mission.start(settings.mission.points[7].coordinates, settings.mission.points[7].password, 450000);
  mission.update(675000);
  BluetoothCommand command;
  command.id = 5;
  command.operation = BluetoothOperation::Status;
  BluetoothSnapshot snapshot;
  snapshot.mission = &mission;
  snapshot.now_ms = 675000;
  snapshot.display_ready = true;
  TEST_ASSERT_TRUE(encodeBluetoothReply(frame, sizeof(frame), command, nullptr, nullptr, &snapshot) > 0);
  TEST_ASSERT_NULL(strstr(frame, "password"));
  TEST_ASSERT_NULL(strstr(frame, "admin_pin"));
  StaticJsonDocument<4096> doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, static_cast<const char*>(frame)));
  TEST_ASSERT_EQUAL_UINT32(675000, doc["status"]["sample_ms"].as<uint32_t>());
  TEST_ASSERT_EQUAL_UINT32(2, doc["status"]["armies"].size());
  TEST_ASSERT_EQUAL_STRING("Centro de mando7", doc["status"]["point_names"][7].as<const char*>());
  TEST_ASSERT_EQUAL_UINT32(8, doc["status"]["armies"][0]["points"].size());
  TEST_ASSERT_EQUAL_UINT32(50, doc["status"]["armies"][0]["points"][7]["percent"].as<uint32_t>());
  TEST_ASSERT_EQUAL_UINT32(25, doc["status"]["armies"][1]["points"][7]["percent"].as<uint32_t>());
  TEST_ASSERT_EQUAL_STRING("ESP", doc["status"]["army"].as<const char*>());
  // El get completo tambien cabe con nombres y credenciales al limite.
  command.operation = BluetoothOperation::Get;
  TEST_ASSERT_TRUE(encodeBluetoothReply(frame, sizeof(frame), command, nullptr, &settings, &snapshot) > 0);
  setFrame(settings);
  TEST_ASSERT_NULL(decodeBluetoothCommand(frame, settings, command));
  TEST_ASSERT_EQUAL_STRING("Centro de mando7", command.settings.mission.points[7].name);
}

void test_position_names_persist_and_migrate_legacy_points_without_losing_credentials() {
  auto settings = defaults();
  strcpy(settings.mission.points[0].name, "Oficina");
  strcpy(settings.mission.points[1].name, "Iglesia");
  strcpy(settings.mission.points[2].name, "Centro de mando");
  TEST_ASSERT_TRUE(encodeStoredSettings(settings, frame, sizeof(frame)) > 0);
  auto restored = defaults();
  TEST_ASSERT_TRUE(decodeStoredSettings(frame, restored));
  TEST_ASSERT_EQUAL_STRING("Oficina", restored.mission.points[0].name);
  TEST_ASSERT_EQUAL_STRING("Centro de mando", restored.mission.points[2].name);
  TEST_ASSERT_TRUE(encodeStoredSettings(settings, frame, sizeof(frame)) > 0);
  StaticJsonDocument<4096> doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, static_cast<const char*>(frame)));
  for (JsonObject point : doc["config"]["mission"]["points"].as<JsonArray>()) point.remove("name");
  serializeJson(doc, frame, sizeof(frame));
  TEST_ASSERT_TRUE(decodeStoredSettings(frame, restored));
  TEST_ASSERT_EQUAL_STRING("P1", restored.mission.points[0].name);
  TEST_ASSERT_EQUAL_STRING("P3", restored.mission.points[2].name);
  TEST_ASSERT_EQUAL_STRING("101", restored.mission.points[0].coordinates);
  TEST_ASSERT_EQUAL_STRING("1111", restored.mission.points[0].password);
  setFrame(settings);
  TEST_ASSERT_FALSE(deserializeJson(doc, static_cast<const char*>(frame)));
  doc["config"]["mission"]["points"][0]["name"] = "12345678901234567";
  serializeJson(doc, frame, sizeof(frame));
  BluetoothCommand command;
  TEST_ASSERT_EQUAL_STRING("CONFIG", decodeBluetoothCommand(frame, settings, command));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_position_names_persist_and_migrate_legacy_points_without_losing_credentials);
  RUN_TEST(test_unit_names_persist_and_legacy_nvs_gets_safe_defaults);
  RUN_TEST(test_invalid_names_and_army_commands_are_rejected_atomically);
  RUN_TEST(test_live_status_covers_both_armies_eight_points_and_has_no_credentials);
  RUN_TEST(test_persistent_settings_roundtrip_preserves_credentials_parameters_and_revision);
  RUN_TEST(test_invalid_or_new_schema_storage_leaves_existing_configuration_untouched);
  RUN_TEST(test_set_decoding_is_atomic_and_preserves_pin_when_not_changed);
  RUN_TEST(test_set_rejects_overflow_numeric_strings_zero_durations_and_duplicate_points);
  RUN_TEST(test_protocol_requires_version_identifier_and_known_operation);
  RUN_TEST(test_conquest_provisioning_validates_config_and_redacts_key);
  RUN_TEST(test_get_snapshot_covers_eight_points_masks_admin_pin_and_fits_frame);
  RUN_TEST(test_fragmented_crlf_frames_and_overflow_discard_entire_command);
  RUN_TEST(test_bluetooth_snapshot_identifies_selected_army_and_its_own_progress);
  RUN_TEST(test_access_requires_pin_reauth_after_disconnect_and_limits_attempts_across_connections);
  RUN_TEST(test_mutations_require_paused_mission_released_controls_and_no_organizer_lock);
  RUN_TEST(test_gameplay_uses_runtime_capture_neutralize_and_token_parameters);
  return UNITY_END();
}
