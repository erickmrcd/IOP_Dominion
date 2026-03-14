#pragma once

#include <Arduino.h>
#include <stdint.h>

namespace iop {

constexpr uint8_t kInvalidNodeId = 0;
constexpr uint8_t kMaxNetworkNodes = 4;

enum class Team : uint8_t {
  None = 0,
  Blue = 1,
  Red = 2,
};

enum class NodeRole : uint8_t {
  Point = 1,
  Admin = 2,
};

enum class ControlState : uint8_t {
  NEUTRAL_IDLE = 0,
  BLUE_CAPTURING = 1,
  RED_CAPTURING = 2,
  BLUE_OWNED = 3,
  RED_OWNED = 4,
  BLUE_NEUTRALIZING = 5,
  RED_NEUTRALIZING = 6,
};

enum class MessageType : uint8_t {
  HELLO = 1,
  HEARTBEAT = 2,
  STATE_SNAPSHOT = 3,
  ACK = 4,
  CONFIG_SYNC = 5,
  ADMIN_COMMAND = 6,
};

enum class BuzzerMode : uint8_t {
  Off = 0,
  Pulse = 1,
  Constant = 2,
};

struct ButtonSnapshot {
  bool blue_pressed = false;
  bool red_pressed = false;
  bool blue_edge_pressed = false;
  bool red_edge_pressed = false;
  bool blue_edge_released = false;
  bool red_edge_released = false;
  uint32_t blue_held_ms = 0;
  uint32_t red_held_ms = 0;
};

struct OutputFrame {
  bool blue_button_light = false;
  bool red_button_light = false;
  bool blue_strip = false;
  bool red_strip = false;
  bool blue_strip_blink = false;
  bool red_strip_blink = false;
};

struct LocalNodeStatus {
  uint8_t node_id = 0;
  NodeRole role = NodeRole::Point;
  ControlState state = ControlState::NEUTRAL_IDLE;
  Team owner = Team::None;
  Team active_team = Team::None;
  uint8_t capture_progress_percent = 0;
  uint16_t token_count = 0;
  uint32_t state_since_ms = 0;
  uint32_t last_update_ms = 0;
  uint32_t logical_tick = 0;
};

struct RemoteNodeStatus {
  uint8_t node_id = 0;
  bool online = false;
  Team owner = Team::None;
  ControlState state = ControlState::NEUTRAL_IDLE;
  uint8_t capture_progress_percent = 0;
  uint16_t token_count = 0;
  uint32_t logical_tick = 0;
  uint32_t last_seen_ms = 0;
};

struct LoRaPacket {
  uint8_t protocol_version;
  uint8_t node_id;
  uint8_t role;
  uint8_t message_type;
  uint8_t owner_state;
  uint8_t control_state;
  uint8_t active_team;
  uint8_t capture_progress;
  uint16_t token_count;
  uint32_t logical_tick;
  uint32_t uptime_ms;
  uint8_t checksum;
} __attribute__((packed));

constexpr bool isOwnedState(const ControlState state) {
  return state == ControlState::BLUE_OWNED || state == ControlState::RED_OWNED;
}

constexpr bool isProgressState(const ControlState state) {
  return state == ControlState::BLUE_CAPTURING || state == ControlState::RED_CAPTURING ||
         state == ControlState::BLUE_NEUTRALIZING || state == ControlState::RED_NEUTRALIZING;
}

constexpr Team ownerFromState(const ControlState state) {
  switch (state) {
    case ControlState::BLUE_OWNED:
      return Team::Blue;
    case ControlState::RED_OWNED:
      return Team::Red;
    default:
      return Team::None;
  }
}

constexpr Team activeTeamFromState(const ControlState state) {
  switch (state) {
    case ControlState::BLUE_CAPTURING:
    case ControlState::BLUE_NEUTRALIZING:
      return Team::Blue;
    case ControlState::RED_CAPTURING:
    case ControlState::RED_NEUTRALIZING:
      return Team::Red;
    default:
      return Team::None;
  }
}

constexpr uint8_t remoteIndexFromNodeId(const uint8_t node_id) {
  return node_id > 0 ? static_cast<uint8_t>(node_id - 1U) : 0U;
}

inline const char* teamShortName(const Team team) {
  switch (team) {
    case Team::Blue:
      return "AZ";
    case Team::Red:
      return "RO";
    default:
      return "--";
  }
}

inline const char* teamLongName(const Team team) {
  switch (team) {
    case Team::Blue:
      return "AZUL";
    case Team::Red:
      return "ROJO";
    default:
      return "NEUTRAL";
  }
}

inline const char* controlStateName(const ControlState state) {
  switch (state) {
    case ControlState::NEUTRAL_IDLE:
      return "NEUTRAL_IDLE";
    case ControlState::BLUE_CAPTURING:
      return "BLUE_CAPTURING";
    case ControlState::RED_CAPTURING:
      return "RED_CAPTURING";
    case ControlState::BLUE_OWNED:
      return "BLUE_OWNED";
    case ControlState::RED_OWNED:
      return "RED_OWNED";
    case ControlState::BLUE_NEUTRALIZING:
      return "BLUE_NEUTRALIZING";
    case ControlState::RED_NEUTRALIZING:
      return "RED_NEUTRALIZING";
    default:
      return "UNKNOWN";
  }
}

}  // namespace iop

static_assert(sizeof(iop::LoRaPacket) == 19, "LoRaPacket size must stay stable");

