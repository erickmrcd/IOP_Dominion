#pragma once

#include <stddef.h>
#include <stdint.h>

#include "core/state_machine.h"
#include "core/token_system.h"
#include "core/types.h"

namespace iop {

class GameLogic {
 public:
  GameLogic() = default;

  void begin(uint32_t now_ms);
  bool update(uint32_t now_ms, const ButtonSnapshot& buttons);
  void applyIncomingPacket(const LoRaPacket& packet, uint32_t now_ms);

  const LocalNodeStatus& localStatus() const;
  const RemoteNodeStatus* remoteStatuses() const;
  size_t remoteStatusCount() const;

  OutputFrame buildOutputFrame() const;
  BuzzerMode buzzerMode(uint32_t now_ms) const;
  bool consumeBroadcastFlag();

 private:
  void initializeRemoteTable();
  void expireRemoteNodes(uint32_t now_ms);
  RemoteNodeStatus* remoteSlot(uint8_t node_id);

  StateMachine state_machine_;
  TokenSystem token_system_;
  LocalNodeStatus local_status_;
  RemoteNodeStatus remote_statuses_[kMaxNetworkNodes];
  bool broadcast_requested_ = false;
  uint32_t domination_buzzer_until_ms_ = 0;
};

}  // namespace iop

