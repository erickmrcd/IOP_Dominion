#pragma once

#include <stddef.h>
#include <stdint.h>

#include "core/protocol.h"
#include "core/state_machine.h"
#include "core/token_system.h"
#include "core/types.h"

namespace iop {

class GameLogic {
 public:
  void begin(uint32_t now_ms);
  bool update(uint32_t now_ms, const ButtonSnapshot& buttons);
  bool setSubsystemHealth(bool display_ready, bool lora_ready, bool degraded_mode);
  void applyIncomingPacket(const StatePacket& packet, uint32_t now_ms);

  const LocalNodeStatus& localStatus() const;
  const RemoteNodeStatus* remoteStatuses() const;
  size_t remoteStatusCount() const;

  OutputFrame buildOutputFrame() const;
  BuzzerMode buzzerMode() const;

  bool needsBroadcast() const;
  void markBroadcastSent();

 private:
  void initializeRemoteTable();
  void expireRemoteNodes(uint32_t now_ms);
  RemoteNodeStatus* remoteSlot(uint8_t node_id);

  StateMachine state_machine_;
  TokenSystem token_system_;
  LocalNodeStatus local_status_;
  RemoteNodeStatus remote_statuses_[constants::kMaxNetworkNodes];
  bool broadcast_pending_ = false;
};

}  // namespace iop
