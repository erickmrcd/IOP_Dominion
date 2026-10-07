#include "ble/ble_protocol.h"

#include <string.h>
#include "config/feature_flags.h"
#include "core/match_config.h"

namespace iop::ble {
static_assert(11 + sizeof(config::ble::kFirmwareVersion) - 1 +
  sizeof(config::ble::kHardwareProfile) - 1 + config::ble::kNameLength <= config::ble::kMaxPacketSize,
  "Identity must fit the bounded codec buffer");
namespace {
uint16_t get16(const uint8_t* p) { return uint16_t(p[0]) | (uint16_t(p[1]) << 8); }
uint32_t get32(const uint8_t* p) { return uint32_t(get16(p)) | (uint32_t(get16(p + 2)) << 16); }
void put16(uint8_t* p, uint16_t v) { p[0] = uint8_t(v); p[1] = uint8_t(v >> 8); }
void put32(uint8_t* p, uint32_t v) { put16(p, uint16_t(v)); put16(p + 2, uint16_t(v >> 16)); }
bool timing(uint32_t v) { return v >= config::ble::kMinTimingMs && v <= config::ble::kMaxTimingMs; }
}

Result decodeRequest(const uint8_t* data, size_t size, Request& request) {
  request = Request{};
  // Preserve correlation even for a malformed/version-mismatched command.
  if (data != nullptr && size >= kCommandHeaderSize) {
    request.command = static_cast<Command>(data[1]);
    request.request_id = get16(data + 2);
  }
  if (data == nullptr || size < kCommandHeaderSize || size > kCommandHeaderSize + kConfigSize)
    return Result::InvalidArgument;
  if (data[0] != config::ble::kProtocolVersion) return Result::Unsupported;
  if (data[1] < 1 || data[1] > 10) return Result::Unsupported;
  const size_t expected = request.command == Command::SetConfig ? kConfigSize : 0;
  if (size != kCommandHeaderSize + expected) return Result::InvalidArgument;
  request.payload_size = expected;
  if (expected) memcpy(request.payload, data + kCommandHeaderSize, expected);
  return Result::Success;
}

Result decodeConfig(const uint8_t* data, size_t size, ConfigDto& dto) {
  dto = ConfigDto{};
  if (data == nullptr || size != kConfigSize) return Result::InvalidArgument;
  if (data[0] != config::ble::kProtocolVersion) return Result::Unsupported;
  dto.node_id = data[1]; dto.role = static_cast<NodeRole>(data[2]);
  dto.mode = static_cast<GameModeType>(data[3]); dto.active_node_count = data[4];
  dto.revision = get16(data + 5); dto.superiority_hold_ms = get32(data + 7);
  dto.capture_hold_ms = get32(data + 11); dto.neutralize_hold_ms = get32(data + 15);
  bool terminated = false;
  for (size_t i = 0; i < config::ble::kNameLength; ++i) {
    const uint8_t c = data[19 + i];
    if (c == 0) terminated = true;
    else if (terminated || c < 32 || c > 126) return Result::InvalidArgument;
    dto.name[i] = static_cast<char>(c);
  }
  if (dto.name[0] == '\0') return Result::InvalidArgument;
  return Result::Success;
}

Result mapConfig(const ConfigDto& dto, const MatchConfig& current_match,
                 const config::node::NodeRuntimeConfig& current_node,
                 MatchConfig& next_match, config::node::NodeRuntimeConfig& next_node) {
  if (dto.node_id != current_node.node_id || dto.role != current_node.role)
    return Result::Unsupported;  // Identity is build-time configuration.
  if (dto.revision != current_match.config_revision) return Result::Rejected;
  if (static_cast<uint8_t>(dto.mode) < 1 || static_cast<uint8_t>(dto.mode) > 4 ||
      dto.active_node_count == 0 || dto.active_node_count > constants::kMaxNetworkNodes ||
      !timing(dto.superiority_hold_ms) || !timing(dto.capture_hold_ms) || !timing(dto.neutralize_hold_ms))
    return Result::InvalidArgument;
  if (dto.mode == GameModeType::CONQUEST_SUPERIORITY && !config::flags::kEnableConquestSuperiorityMode)
    return Result::Unsupported;
  next_match = current_match;
  next_node = current_node;
  setGameMode(next_match, dto.mode);
  setActiveNodeCount(next_match, dto.active_node_count);
  next_match.superiority_hold_ms = dto.superiority_hold_ms;
  next_node.capture_hold_ms = dto.capture_hold_ms;
  next_node.neutralize_hold_ms = dto.neutralize_hold_ms;
  bumpMatchConfigRevision(next_match);
  return Result::Success;
}

Packet encodeConfig(const MatchConfig& match, const config::node::NodeRuntimeConfig& node) {
  Packet p; p.size = kConfigSize;
  p.bytes[0] = config::ble::kProtocolVersion; p.bytes[1] = node.node_id;
  p.bytes[2] = uint8_t(node.role); p.bytes[3] = uint8_t(match.game_mode);
  p.bytes[4] = match.active_node_count; put16(p.bytes + 5, match.config_revision);
  put32(p.bytes + 7, match.superiority_hold_ms); put32(p.bytes + 11, node.capture_hold_ms);
  put32(p.bytes + 15, node.neutralize_hold_ms);
  if (node.visible_name) {
    for (size_t i = 0; i < config::ble::kNameLength && node.visible_name[i]; ++i)
      p.bytes[19 + i] = uint8_t(node.visible_name[i]);
  }
  return p;
}
Packet encodeStatus(const Snapshot& s) {
  Packet p; p.size = kStatusSize;
  p.bytes[0] = config::ble::kProtocolVersion; p.bytes[1] = s.node.node_id;
  p.bytes[2] = uint8_t(s.node.role); p.bytes[3] = uint8_t(s.local.state);
  p.bytes[4] = uint8_t(s.local.owner);
  p.bytes[5] = uint8_t(objectiveAvailabilityForNode(s.global, s.node.node_id));
  p.bytes[6] = uint8_t(s.match.game_mode); p.bytes[7] = uint8_t(s.global.global_quality);
  p.bytes[8] = uint8_t(s.global.superiority); p.bytes[9] = uint8_t(s.global.winner);
  p.bytes[10] = s.network.local_transport_ready; p.bytes[11] = s.network.distributed_enabled;
  p.bytes[12] = uint8_t(s.access); p.bytes[13] = uint8_t(s.self_test);
  put16(p.bytes + 14, s.errors); put16(p.bytes + 16, s.match.config_revision);
  p.bytes[18] = s.local.capture_progress_percent;
  p.bytes[19] = (s.global.degraded ? 1 : 0) | (s.global.config_mismatch_detected ? 2 : 0) |
                (s.match.organizer_present ? 4 : 0) | (s.match.config_locked ? 8 : 0);
  return p;
}
Packet encodeRemotes(const Snapshot& s) {
  Packet p; p.size = 2; p.bytes[0] = config::ble::kProtocolVersion;
  const size_t count = s.remote_count < constants::kMaxNetworkNodes ? s.remote_count : constants::kMaxNetworkNodes;
  for (size_t i = 0; i < count; ++i) {
    if (s.remotes[i].node_id == 0 || s.remotes[i].node_id == s.node.node_id) continue;
    p.bytes[p.size++] = s.remotes[i].node_id;
    p.bytes[p.size++] = uint8_t(s.remotes[i].health);
    ++p.bytes[1];
  }
  return p;
}
Packet encodeDiagnostics(const Snapshot& s) {
  Packet p; p.size = kDiagnosticsSize;
  p.bytes[0] = config::ble::kProtocolVersion; p.bytes[1] = s.network.local_transport_ready;
  p.bytes[2] = s.ble_health; p.bytes[3] = uint8_t(s.self_test);
  put32(p.bytes + 4, s.uptime_ms); put16(p.bytes + 8, s.errors);
  p.bytes[10] = s.reset_reason; put16(p.bytes + 11, s.self_test_checks);
  // 13..19 reserved: telemetry validity=0, RSSI/SNR/RX/TX/battery/voltage unavailable.
  return p;
}
Packet encodeIdentity(const Snapshot& s) {
  Packet p; p.bytes[0] = config::ble::kProtocolVersion; p.bytes[1] = s.node.node_id;
  p.bytes[2] = uint8_t(s.node.role); p.bytes[3] = s.node.distributed.protocol_version;
  put32(p.bytes + 4, s.uptime_ms); p.size = 11;
  const char* values[] = {config::ble::kFirmwareVersion, config::ble::kHardwareProfile,
                          s.node.visible_name ? s.node.visible_name : ""};
  for (size_t i = 0; i < 3; ++i) {
    // Long GATT read; explicitly bounded, including a full 16-byte logical name.
    const size_t limit = i == 2 ? config::ble::kNameLength : strlen(values[i]);
    for (size_t j = 0; j < limit && values[i][j] && p.size < sizeof(p.bytes); ++j) {
      p.bytes[p.size++] = uint8_t(values[i][j]); ++p.bytes[8 + i];
    }
  }
  return p;
}
Packet encodeResponse(Command command, uint16_t id, Result result) {
  Packet p; p.size = kResponseSize; p.bytes[0] = config::ble::kProtocolVersion;
  p.bytes[1] = uint8_t(command); put16(p.bytes + 2, id); p.bytes[4] = uint8_t(result);
  return p;
}
}  // namespace iop::ble
