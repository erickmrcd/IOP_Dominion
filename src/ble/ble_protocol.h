#pragma once

#include <stddef.h>
#include <stdint.h>
#include "config/ble_config.h"
#include "config/node_config.h"
#include "core/types.h"

namespace iop::ble {
// All custom UUIDs use suffix -7b3a-4b6e-9f20-494f50444f4d.
constexpr char kDeviceService[] = "d0101000-7b3a-4b6e-9f20-494f50444f4d";
constexpr char kIdentityCharacteristic[] = "d0101001-7b3a-4b6e-9f20-494f50444f4d";
constexpr char kStatusService[] = "d0102000-7b3a-4b6e-9f20-494f50444f4d";
constexpr char kStatusCharacteristic[] = "d0102001-7b3a-4b6e-9f20-494f50444f4d";
constexpr char kRemotesCharacteristic[] = "d0102002-7b3a-4b6e-9f20-494f50444f4d";
constexpr char kConfigService[] = "d0103000-7b3a-4b6e-9f20-494f50444f4d";
constexpr char kConfigCharacteristic[] = "d0103001-7b3a-4b6e-9f20-494f50444f4d";
constexpr char kDiagnosticsService[] = "d0104000-7b3a-4b6e-9f20-494f50444f4d";
constexpr char kDiagnosticsCharacteristic[] = "d0104001-7b3a-4b6e-9f20-494f50444f4d";
constexpr char kMaintenanceService[] = "d0105000-7b3a-4b6e-9f20-494f50444f4d";
constexpr char kCommandCharacteristic[] = "d0105001-7b3a-4b6e-9f20-494f50444f4d";
constexpr char kResponseCharacteristic[] = "d0105002-7b3a-4b6e-9f20-494f50444f4d";

enum class Command : uint8_t {
  GetStatus = 1, GetConfig = 2, SetConfig = 3, GetDiagnostics = 4,
  RunSelfTest = 5, RequestSnapshot = 6, EnterMaintenance = 7,
  ExitMaintenance = 8, ClearErrors = 9, RestartSubsystem = 10,
};
enum class Result : uint8_t {
  Success = 0, Rejected = 1, InvalidArgument = 2, ForbiddenState = 3,
  Unsupported = 4, InternalError = 5,
};
enum class AccessMode : uint8_t { Monitor = 0, Config = 1, Maintenance = 2 };
enum class SelfTestState : uint8_t { NotRun = 0, Running = 1, Completed = 2 };
enum Error : uint16_t {
  DisplayUnavailable = 1, LoRaUnavailable = 2, ConfigMismatch = 4,
  BleUnavailable = 8, QueueOverflow = 16,
};

constexpr size_t kConfigSize = 35;
constexpr size_t kCommandHeaderSize = 4;
constexpr size_t kStatusSize = 20;
constexpr size_t kDiagnosticsSize = 20;
constexpr size_t kResponseSize = 5;
struct Packet { uint8_t bytes[config::ble::kMaxPacketSize]{}; size_t size = 0; };
struct Request {
  Command command = Command::GetStatus;
  uint16_t request_id = 0;
  uint8_t payload[kConfigSize]{};
  size_t payload_size = 0;
};
// Transport DTO only; its fields are mapped to existing NodeRuntimeConfig/MatchConfig.
struct ConfigDto {
  uint8_t node_id = 0;
  NodeRole role = NodeRole::Point;
  GameModeType mode = GameModeType::Unknown;
  uint8_t active_node_count = 0;
  uint16_t revision = 0;
  uint32_t superiority_hold_ms = 0;
  uint32_t capture_hold_ms = 0;
  uint32_t neutralize_hold_ms = 0;
  char name[config::ble::kNameLength + 1]{};
};
struct Snapshot {
  config::node::NodeRuntimeConfig node{};
  MatchConfig match{};
  LocalNodeStatus local{};
  GlobalMatchState global{};
  NetworkHealthSummary network{};
  RemoteNodeStatus remotes[constants::kMaxNetworkNodes]{};
  size_t remote_count = 0;
  AccessMode access = AccessMode::Monitor;
  SelfTestState self_test = SelfTestState::NotRun;
  uint16_t self_test_checks = 0;
  uint16_t errors = 0;
  uint32_t uptime_ms = 0;
  uint8_t reset_reason = 0;
  uint8_t ble_health = 0;
};

Result decodeRequest(const uint8_t* data, size_t size, Request& request);
Result decodeConfig(const uint8_t* data, size_t size, ConfigDto& dto);
Result mapConfig(const ConfigDto& dto, const MatchConfig& current_match,
                 const config::node::NodeRuntimeConfig& current_node,
                 MatchConfig& next_match, config::node::NodeRuntimeConfig& next_node);
Packet encodeConfig(const MatchConfig& match, const config::node::NodeRuntimeConfig& node);
Packet encodeStatus(const Snapshot& snapshot);
Packet encodeRemotes(const Snapshot& snapshot);
Packet encodeDiagnostics(const Snapshot& snapshot);
Packet encodeIdentity(const Snapshot& snapshot);
Packet encodeResponse(Command command, uint16_t request_id, Result result);
}  // namespace iop::ble
