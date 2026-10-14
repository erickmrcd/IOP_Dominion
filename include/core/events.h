#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

enum class SystemEventType : uint8_t {
  None = 0,
  ButtonPressed = 1,
  ButtonReleased = 2,
  HoldThresholdReached = 3,
  CaptureCompleted = 4,
  NeutralizationCompleted = 5,
  SelfTestModeRequested = 6,
};

struct SystemEvent {
  SystemEventType type = SystemEventType::None;
  Team team = Team::None;
  uint8_t source_node_id = 0;
  uint32_t timestamp_ms = 0;
  uint32_t value = 0;
};

enum class RemoteEventType : uint8_t {
  None = 0,
  HeartbeatReceived = 1,
  SnapshotReceived = 2,
  StateChanged = 3,
  NodeStale = 4,
  NodeOffline = 5,
  CommRecovered = 6,
  ErrorStatusReceived = 7,
  MatchConfigReceived = 8,
  SuperiorityStartedReceived = 9,
  SuperiorityLostReceived = 10,
  ObjectiveWarningReceived = 11,
  ObjectiveDisabledReceived = 12,
  MatchWonReceived = 13,
};

struct RemoteEvent {
  RemoteEventType type = RemoteEventType::None;
  uint8_t source_node_id = 0;
  uint8_t message_type = 0;
  NodeConnectivityState previous_health = NodeConnectivityState::Unknown;
  NodeConnectivityState current_health = NodeConnectivityState::Unknown;
  uint32_t timestamp_ms = 0;
  uint32_t value = 0;
};

}  // namespace iop
