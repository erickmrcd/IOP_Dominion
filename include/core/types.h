#pragma once

#include <stdint.h>

#include "core/constants.h"

namespace iop {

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
  SIGNALING_CAPTURE_COMPLETE = 7,
  ERROR_OR_DEGRADED_MODE = 8,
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

struct StatusLedFrame {
  bool blue_on = false;
  bool red_on = false;
  bool blue_blink = false;
  bool red_blink = false;
};

struct OutputFrame {
  bool blue_button_light_on = false;
  bool red_button_light_on = false;
  bool blue_button_light_blink = false;
  bool red_button_light_blink = false;
  bool blue_area_light_on = false;
  bool red_area_light_on = false;
  bool blue_area_light_blink = false;
  bool red_area_light_blink = false;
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
  bool display_ready = false;
  bool lora_ready = false;
  bool degraded_mode = false;
  bool self_test_active = false;
};

struct RemoteNodeStatus {
  uint8_t node_id = 0;
  bool online = false;
  bool degraded_mode = false;
  bool self_test_active = false;
  Team owner = Team::None;
  ControlState state = ControlState::NEUTRAL_IDLE;
  uint8_t capture_progress_percent = 0;
  uint16_t token_count = 0;
  uint32_t logical_tick = 0;
  uint32_t last_seen_ms = 0;
};

constexpr bool isOwnedState(const ControlState state) {
  return state == ControlState::BLUE_OWNED || state == ControlState::RED_OWNED;
}

constexpr bool isTokenDrainState(const ControlState state) {
  return isOwnedState(state) || state == ControlState::SIGNALING_CAPTURE_COMPLETE;
}

constexpr bool isProgressState(const ControlState state) {
  return state == ControlState::BLUE_CAPTURING || state == ControlState::RED_CAPTURING ||
         state == ControlState::BLUE_NEUTRALIZING || state == ControlState::RED_NEUTRALIZING;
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
      return "B";
    case Team::Red:
      return "R";
    default:
      return "-";
  }
}

inline const char* teamLongName(const Team team) {
  switch (team) {
    case Team::Blue:
      return "BLUE";
    case Team::Red:
      return "RED";
    default:
      return "NONE";
  }
}

inline const char* controlStateShortName(const ControlState state) {
  switch (state) {
    case ControlState::NEUTRAL_IDLE:
      return "NTRL";
    case ControlState::BLUE_CAPTURING:
      return "BCAP";
    case ControlState::RED_CAPTURING:
      return "RCAP";
    case ControlState::BLUE_OWNED:
      return "BOWN";
    case ControlState::RED_OWNED:
      return "ROWN";
    case ControlState::BLUE_NEUTRALIZING:
      return "BNEU";
    case ControlState::RED_NEUTRALIZING:
      return "RNEU";
    case ControlState::SIGNALING_CAPTURE_COMPLETE:
      return "SIGN";
    case ControlState::ERROR_OR_DEGRADED_MODE:
      return "DEG";
    default:
      return "UNKN";
  }
}

}  // namespace iop
