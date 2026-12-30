#pragma once

#include <stddef.h>
#include <stdint.h>

#include "core/events.h"
#include "core/match_config.h"
#include "core/protocol.h"
#include "core/types.h"

namespace iop {

class DistributedState {
 public:
  void begin(uint8_t local_node_id, const MatchConfig& match_config, bool enabled,
             bool transport_ready, uint32_t now_ms);
  bool setMatchConfig(const MatchConfig& match_config);
  void setTransportHealth(bool transport_ready);
  bool applyPacket(const StatePacket& packet, uint32_t now_ms);
  bool reviewTimeouts(uint32_t now_ms);

  MessageType immediateMessageType(const LocalNodeStatus& local_status,
                                   const SystemEvent& local_event) const;
  MessageType periodicMessageType(const LocalNodeStatus& local_status) const;
  StatePacket makePacket(const LocalNodeStatus& local_status, const MatchConfig& match_config,
                         MessageType message_type, uint32_t now_ms);

  const RemoteNodeStatus* remoteStatuses() const;
  size_t remoteStatusCount() const;
  const NetworkHealthSummary& networkSummary() const;
  const RemoteEvent& lastRemoteEvent() const;
  const MatchProgress* matchProgress(uint32_t now_ms) const;

 private:
  void initializeRemoteTable();
  void refreshSummary();
  RemoteNodeStatus* remoteSlot(uint8_t node_id);
  bool shouldAcceptStateUpdate(const StatePacket& packet, const RemoteNodeStatus& slot) const;
  bool applyMatchProgress(const StatePacket& packet, uint32_t now_ms);
  RemoteEventType classifyPacketEvent(MessageType message_type,
                                      NodeConnectivityState previous_health,
                                      ControlState previous_state, Team previous_owner,
                                      uint32_t previous_logical_tick) const;
  void publishRemoteEvent(RemoteEventType type, uint8_t source_node_id, uint8_t message_type,
                          NodeConnectivityState previous_health,
                          NodeConnectivityState current_health,
                          uint32_t now_ms, uint32_t value = 0);

  uint8_t local_node_id_ = 0;
  uint16_t next_sequence_ = 0;
  bool enabled_ = false;
  bool transport_ready_ = false;
  MatchConfig match_config_{};
  RemoteNodeStatus remote_statuses_[constants::kMaxNetworkNodes]{};
  NetworkHealthSummary summary_{};
  RemoteEvent last_remote_event_{};
  MatchProgress match_progress_{};
  uint32_t progress_seen_ms_ = 0;
  uint32_t progress_uptime_ms_ = 0;
  uint16_t progress_sequence_ = 0;
  bool progress_received_ = false;
};

}  // namespace iop
