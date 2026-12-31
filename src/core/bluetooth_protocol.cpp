#include "core/bluetooth_protocol.h"

#include <ArduinoJson.h>
#include <string.h>
#include <stdio.h>
#include "config/app_config.h"
#include "config/bluetooth_config.h"
#include "config/node_config.h"

namespace iop {
namespace {

bool readNumber(JsonObjectConst object, const char* key, uint32_t minimum,
                uint32_t maximum, uint32_t& value) {
  JsonVariantConst field = object[key];
  if (!field.is<uint32_t>() || field.is<bool>()) return false;
  value = field.as<uint32_t>();
  return value >= minimum && value <= maximum;
}

bool copyText(JsonVariantConst source, char* destination, size_t capacity) {
  if (!source.is<const char*>()) return false;
  const char* text = source.as<const char*>();
  if (strlen(text) >= capacity) return false;
  strcpy(destination, text);
  return true;
}

bool readSettings(JsonObjectConst object, const RuntimeSettings& current, RuntimeSettings& out) {
  if (object.isNull()) return false;
  RuntimeSettings candidate = current;
  uint32_t value = 0;
  if (!readNumber(object, "mode", 1, static_cast<uint8_t>(GameModeType::LOCAL_RELAY), value))
    return false;
  candidate.mode = static_cast<GameModeType>(value);
  if (!readNumber(object, "active_nodes", 1, config::node::maxActiveNodes(), value)) return false;
  candidate.active_nodes = value;
  if (!readNumber(object, "small_map", 1, constants::kMaxNetworkNodes, value)) return false;
  candidate.small_map_threshold = value;
  if (!readNumber(object, "capture_ms", 100, 86400000, candidate.local.capture_hold_ms) ||
      !readNumber(object, "neutralize_ms", 100, 86400000, candidate.local.neutralize_hold_ms) ||
      !readNumber(object, "token_ms", 100, 86400000, candidate.local.token_duration_ms) ||
      !readNumber(object, "superiority_ms", 100, 86400000, candidate.superiority_hold_ms) ||
      !readNumber(object, "warning_ms", 0, candidate.superiority_hold_ms, candidate.disable_warning_ms) ||
      !readNumber(object, "drain_ms", 100, 86400000, candidate.drain_interval_ms)) return false;
  if ((object.containsKey("hill_hold_ms") &&
       !readNumber(object, "hill_hold_ms", 100, 86400000, candidate.hill_hold_ms)) ||
      (object.containsKey("rush_duration_ms") &&
       !readNumber(object, "rush_duration_ms", 100, 86400000, candidate.rush_duration_ms))) return false;
  if (!readNumber(object, "tokens", 1, UINT16_MAX, value)) return false;
  candidate.local.total_tokens = value;
  if (!readNumber(object, "tickets", 1, UINT16_MAX, value)) return false;
  candidate.team_tickets = value;
  if (!readNumber(object, "drain_step", 1, UINT8_MAX, value)) return false;
  candidate.drain_step = value;
  JsonObjectConst mission = object["mission"].as<JsonObjectConst>();
  if (!readNumber(mission, "duration_ms", 100, 86400000, candidate.mission.download_duration_ms) ||
      !mission["demo"].is<bool>()) return false;
  candidate.mission.demo_credentials = mission["demo"].as<bool>();
  // Compatibilidad con NVS/app anteriores: recuperar etiquetas por defecto si faltan.
  static constexpr DownloadMissionConfig defaults{};
  memcpy(candidate.mission.army_names, defaults.army_names, sizeof(defaults.army_names));
  if (mission.containsKey("army_names")) {
    JsonArrayConst names = mission["army_names"].as<JsonArrayConst>();
    if (names.isNull() || names.size() != kMissionArmyCount) return false;
    for (uint8_t i = 0; i < kMissionArmyCount; ++i)
      if (!copyText(names[i], candidate.mission.army_names[i], sizeof(candidate.mission.army_names[i])))
        return false;
  }
  JsonArrayConst points = mission["points"].as<JsonArrayConst>();
  if (points.isNull() || points.size() == 0 || points.size() > kMaxMissionPoints) return false;
  candidate.mission.point_count = points.size();
  for (auto& point : candidate.mission.points) point = MissionPointConfig{};
  for (uint8_t i = 0; i < points.size(); ++i) {
    if (!copyText(points[i]["coordinates"], candidate.mission.points[i].coordinates,
                   sizeof(candidate.mission.points[i].coordinates)) ||
        !copyText(points[i]["password"], candidate.mission.points[i].password,
                   sizeof(candidate.mission.points[i].password))) return false;
    if (points[i].containsKey("name")) {
      if (!copyText(points[i]["name"], candidate.mission.points[i].name,
                    sizeof(candidate.mission.points[i].name)) ||
          candidate.mission.points[i].name[0] == '\0') return false;
    } else {
      snprintf(candidate.mission.points[i].name, sizeof(candidate.mission.points[i].name), "P%u", i + 1U);
    }
  }
  if (object.containsKey("admin_pin") &&
      !copyText(object["admin_pin"], candidate.admin_pin, sizeof(candidate.admin_pin))) return false;
  if (validateRuntimeSettings(candidate) != nullptr) return false;
  out = candidate;
  return true;
}

void writeSettings(JsonObject object, const RuntimeSettings& settings, bool include_pin) {
  object["mode"] = static_cast<uint8_t>(settings.mode);
  object["active_nodes"] = settings.active_nodes;
  object["small_map"] = settings.small_map_threshold;
  object["capture_ms"] = settings.local.capture_hold_ms;
  object["neutralize_ms"] = settings.local.neutralize_hold_ms;
  object["token_ms"] = settings.local.token_duration_ms;
  object["tokens"] = settings.local.total_tokens;
  object["superiority_ms"] = settings.superiority_hold_ms;
  object["warning_ms"] = settings.disable_warning_ms;
  object["tickets"] = settings.team_tickets;
  object["drain_step"] = settings.drain_step;
  object["drain_ms"] = settings.drain_interval_ms;
  object["hill_hold_ms"] = settings.hill_hold_ms;
  object["rush_duration_ms"] = settings.rush_duration_ms;
  if (include_pin) object["admin_pin"] = settings.admin_pin;
  JsonObject mission = object.createNestedObject("mission");
  mission["duration_ms"] = settings.mission.download_duration_ms;
  mission["demo"] = settings.mission.demo_credentials;
  JsonArray names = mission.createNestedArray("army_names");
  for (const auto& name : settings.mission.army_names) names.add(name);
  JsonArray points = mission.createNestedArray("points");
  for (uint8_t i = 0; i < settings.mission.point_count; ++i) {
    JsonObject point = points.createNestedObject();
    point["coordinates"] = settings.mission.points[i].coordinates;
    point["password"] = settings.mission.points[i].password;
    char name[kMissionPointNameLength + 1];
    snprintf(name, sizeof(name), "%s", settings.mission.points[i].name);
    if (name[0] == '\0') snprintf(name, sizeof(name), "P%u", i + 1U);
    point["name"] = name;
  }
}

template <size_t N>
size_t finish(const StaticJsonDocument<N>& document, char* output, size_t capacity) {
  if (document.overflowed() || measureJson(document) >= capacity) {
    if (capacity > 0) output[0] = '\0';
    return 0;
  }
  return serializeJson(document, output, capacity);
}

const char* operationName(BluetoothOperation operation) {
  switch (operation) {
    case BluetoothOperation::Auth: return "auth";
    case BluetoothOperation::Get: return "get";
    case BluetoothOperation::Status: return "status";
    case BluetoothOperation::SelectArmy: return "select_army";
    case BluetoothOperation::Set: return "set";
    case BluetoothOperation::Pause: return "pause";
    case BluetoothOperation::Reset: return "reset";
    case BluetoothOperation::OtaBegin: return "ota_begin";
    case BluetoothOperation::OtaWrite: return "ota_write";
    case BluetoothOperation::OtaFinish: return "ota_finish";
    case BluetoothOperation::OtaAbort: return "ota_abort";
    case BluetoothOperation::ConquestStart: return "conquest_start";
    default: return "unknown";
  }
}

}  // namespace

const char* decodeBluetoothCommand(char* frame, const RuntimeSettings& current,
                                   BluetoothCommand& command) {
  command = BluetoothCommand{};
  StaticJsonDocument<4096> document;
  if (deserializeJson(document, frame, DeserializationOption::NestingLimit(6)) ||
      !document.is<JsonObject>()) return "JSON";
  JsonObjectConst object = document.as<JsonObjectConst>();
  uint32_t value;
  if (!readNumber(object, "id", 1, UINT32_MAX, command.id)) return "ID";
  if (!readNumber(object, "v", config::bluetooth::kProtocolVersion,
                  config::bluetooth::kProtocolVersion, value)) return "VERSION";
  const char* op = object["op"] | "";
  if (strcmp(op, "auth") == 0) {
    command.operation = BluetoothOperation::Auth;
    if (!copyText(object["pin"], command.pin, sizeof(command.pin))) return "PIN";
  } else if (strcmp(op, "get") == 0) command.operation = BluetoothOperation::Get;
  else if (strcmp(op, "status") == 0) command.operation = BluetoothOperation::Status;
  else if (strcmp(op, "select_army") == 0) {
    command.operation = BluetoothOperation::SelectArmy;
    const char* army = object["army"] | "";
    if (strcmp(army, "USA") == 0) command.army = MissionArmy::USA;
    else if (strcmp(army, "ESP") == 0) command.army = MissionArmy::ESP;
    else return "ARMY";
  }
  else if (strcmp(op, "pause") == 0) command.operation = BluetoothOperation::Pause;
  else if (strcmp(op, "reset") == 0) command.operation = BluetoothOperation::Reset;
  else if (strcmp(op, "ota_begin") == 0) {
    command.operation = BluetoothOperation::OtaBegin;
    command.profile = object["profile"] | "";
    command.sha256 = object["sha256"] | "";
    command.signature = object["sig"] | "";
    if (!readNumber(object, "size", 1, UINT32_MAX, command.size) ||
        strlen(command.sha256) != 64 || strlen(command.signature) > 100) return "OTA_HEADER";
  } else if (strcmp(op, "ota_write") == 0) {
    command.operation = BluetoothOperation::OtaWrite;
    command.data = object["data"] | "";
    if (!readNumber(object, "offset", 0, UINT32_MAX, command.offset) ||
        !*command.data || strlen(command.data) > 2048) return "OTA_CHUNK";
  } else if (strcmp(op, "ota_finish") == 0) command.operation = BluetoothOperation::OtaFinish;
  else if (strcmp(op, "ota_abort") == 0) command.operation = BluetoothOperation::OtaAbort;
  else if (strcmp(op, "conquest_start") == 0) {
    command.operation = BluetoothOperation::ConquestStart;
    auto& config = command.conquest;
    const char* hex = object["match_key"] | "";
    if (!readNumber(object, "match_id", 1, UINT32_MAX, config.match_id) ||
        !readNumber(object, "interval_ms", 100, 86400000UL, config.interval_ms) ||
        strlen(hex) != sizeof(config.key) * 2U) return "CONQUEST_CONFIG";
    constexpr char alphabet[] = "0123456789abcdef";
    for (size_t i = 0; i < sizeof(config.key); ++i) {
      const auto* high = strchr(alphabet, hex[2U * i]);
      const auto* low = strchr(alphabet, hex[2U * i + 1U]);
      if (!high || !low) return "CONQUEST_CONFIG";
      config.key[i] = (high - alphabet) * 16U + (low - alphabet);
    }
    if (!validConquestConfig(config)) return "CONQUEST_CONFIG";
  } else if (strcmp(op, "set") == 0) {
    command.operation = BluetoothOperation::Set;
    if (!readNumber(object, "base_revision", 0, UINT16_MAX, value)) return "REVISION";
    command.base_revision = value;
    if (!readSettings(object["config"].as<JsonObjectConst>(), current, command.settings))
      return "CONFIG";
  } else return "OPERATION";
  return nullptr;
}

size_t encodeBluetoothReply(char* output, const size_t capacity, const BluetoothCommand& command,
                            const char* error, const RuntimeSettings* settings,
                            const BluetoothSnapshot* snapshot) {
  StaticJsonDocument<4096> document;
  document["v"] = config::bluetooth::kProtocolVersion;
  document["id"] = command.id;
  document["ok"] = error == nullptr;
  document["op"] = operationName(command.operation);
  if (error != nullptr) document["error"] = error;
  if (settings != nullptr && error == nullptr)
    writeSettings(document.createNestedObject("config"), *settings, false);
  if (snapshot != nullptr && error == nullptr) {
    if (command.operation == BluetoothOperation::Get && snapshot->ota_profile)
      document["ota_profile"] = snapshot->ota_profile;
    document["firmware"] = config::app::kFirmwareBuild;
    document["mission_ui"] = 3;
    document["node_id"] = snapshot->node_id;
    document["revision"] = snapshot->revision;
    document["persisted"] = snapshot->persisted;
    document.createNestedArray("experimental_modes");
    JsonObject status = document.createNestedObject("status");
    status["sample_ms"] = snapshot->now_ms;
    status["mode"] = static_cast<uint8_t>(snapshot->mode);
    status["display_ready"] = snapshot->display_ready;
    status["input_stage"] = snapshot->input_stage;
    status["radio_ready"] = snapshot->radio_ready;
    status["locked"] = snapshot->locked;
    status["capture_state"] = controlStateShortName(snapshot->capture_state);
    if (snapshot->territorial) {
      const auto& match = *snapshot->territorial;
      status["winner"] = teamLongName(match.winner);
      status["capture_enabled"] = match.local_node_capturable;
      if (gameModeUsesMatchProgress(match.game_mode)) {
        status["mode_running"] = match.progress.running;
        if (match.game_mode == GameModeType::KING_OF_THE_HILL) {
          status["blue_hold_ms"] = match.progress.blue_hold_ms;
          status["red_hold_ms"] = match.progress.red_hold_ms;
        } else {
          status["rush_remaining_ms"] = match.progress.rush_remaining_ms;
          status["rush_sectors_taken"] = match.progress.rush_sectors_taken;
        }
      }
    }
    if (snapshot->conquest) {
      const auto& conquest = *snapshot->conquest;
      status["conquest_match"] = conquest.config().match_id;
      status["conquest_interval_ms"] = conquest.config().interval_ms;
      status["blue_points"] = conquest.team(Team::Blue).points;
      status["red_points"] = conquest.team(Team::Red).points;
      status["relay_required"] = conquest.required(snapshot->relay_owner);
      status["conquest_winner"] = teamLongName(conquest.winner());
      status["conquest_storage_error"] = conquest.storageError();
    }
    if (snapshot->mission != nullptr) {
      const auto& mission = *snapshot->mission;
      status["army"] = missionArmyCode(mission.army());
      status["army_name"] = mission.armyName(mission.army());
      status["duration_ms"] = mission.status().duration_ms;
      // get/set ya incluyen los nombres en config; evitar duplicarlos en el mismo frame.
      if (settings == nullptr) {
        JsonArray point_names = status.createNestedArray("point_names");
        for (uint8_t i = 0; i < mission.status().point_count; ++i) point_names.add(mission.pointName(i));
      }
      status["completed"] = mission.completedCount();
      status["active_point"] = mission.status().active_point == kNoMissionPoint
                                     ? -1 : static_cast<int>(mission.status().active_point);
      const auto writeProgress = [](JsonArray progress, const DownloadMissionStatus& state) {
        for (uint8_t i = 0; i < state.point_count; ++i) {
          JsonObject point = progress.createNestedObject();
          point["state"] = static_cast<uint8_t>(state.points[i].state);
          point["remaining_ms"] = state.duration_ms - state.points[i].elapsed_ms;
          point["percent"] = missionProgressPercent(state.points[i], state.duration_ms);
        }
      };
      if (command.operation == BluetoothOperation::Status) {
        JsonArray armies = status.createNestedArray("armies");
        for (uint8_t a = 0; a < kMissionArmyCount; ++a) {
          const auto army = static_cast<MissionArmy>(a);
          JsonObject group = armies.createNestedObject();
          group["army"] = missionArmyCode(army);
          group["name"] = mission.armyName(army);
          writeProgress(group.createNestedArray("points"), mission.status(army));
        }
      } else {
        writeProgress(status.createNestedArray("points"), mission.status());
      }
    }
  }
  return finish(document, output, capacity);
}

size_t encodeStoredSettings(const RuntimeSettings& settings, char* output, const size_t capacity) {
  StaticJsonDocument<4096> document;
  document["v"] = 1;
  document["revision"] = settings.revision;
  writeSettings(document.createNestedObject("config"), settings, true);
  return finish(document, output, capacity);
}

bool decodeStoredSettings(char* input, RuntimeSettings& settings) {
  StaticJsonDocument<4096> document;
  if (deserializeJson(document, input, DeserializationOption::NestingLimit(6)) ||
      document["v"] != 1 || !document["config"]["admin_pin"].is<const char*>()) return false;
  RuntimeSettings candidate = settings;
  uint32_t revision;
  if (!readNumber(document.as<JsonObjectConst>(), "revision", 1, UINT16_MAX, revision) ||
      !readSettings(document["config"].as<JsonObjectConst>(), settings, candidate)) return false;
  candidate.revision = revision;
  settings = candidate;
  return true;
}

}  // namespace iop
