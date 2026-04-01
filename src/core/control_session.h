#pragma once

#include <stdint.h>

#include "core/match_config.h"
#include "core/protocol.h"

namespace iop {

struct PendingControlMessage {
  MessageType message_type = MessageType::PING;
  OrganizerControlPacket packet{};
};

class ControlSession {
 public:
  void begin(uint8_t local_node_id, NodeRole local_role, const MatchConfig& initial_config,
             uint32_t now_ms);

  bool selectGameMode(GameModeType game_mode, uint32_t now_ms);
  bool setActiveNodeCount(uint8_t active_node_count, uint32_t now_ms);
  bool toggleActiveNode(uint8_t node_id, uint32_t now_ms);
  bool cycleTopologyPreset(int8_t delta, uint32_t now_ms);
  bool setInitialTeamTickets(uint16_t tickets, uint32_t now_ms);
  bool setRoundTimeLimitSeconds(uint16_t seconds, uint32_t now_ms);
  bool setObserverOnly(bool enabled, uint32_t now_ms);
  bool setOrganizerControlEnabled(bool enabled, uint32_t now_ms);
  bool setConfigPushEnabled(bool enabled, uint32_t now_ms);
  bool applyDraftLocal(uint32_t now_ms);
  bool discardDraft(uint32_t now_ms);
  bool requestConfigPush(uint32_t now_ms);
  bool requestMatchStart(uint32_t now_ms);
  bool requestMatchStop(uint32_t now_ms);
  bool requestMatchReset(uint32_t now_ms);
  bool consumePendingControlMessage(PendingControlMessage& pending_message, uint32_t now_ms);
  void acknowledgeControlPlaceholder(uint32_t now_ms);

  const MatchConfig& activeConfig() const;
  const MatchConfig& draftConfig() const;
  const ControlSessionSnapshot& snapshot() const;

 private:
  void markDraftDirty(uint32_t now_ms);
  void refreshSnapshot();
  MessageType nextPendingControlType() const;
  static TopologyPreset shiftedTopologyPreset(TopologyPreset current, int8_t delta);

  uint8_t local_node_id_ = 0;
  NodeRole local_role_ = NodeRole::Organizer;
  MatchConfig active_config_{};
  MatchConfig draft_config_{};
  ControlSessionSnapshot snapshot_{};
  uint16_t next_control_sequence_ = 0;
};

}  // namespace iop
