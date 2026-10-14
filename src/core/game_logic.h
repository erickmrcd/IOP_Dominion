#pragma once

#include <stddef.h>
#include <stdint.h>

#include "core/events.h"
#include "core/state_machine.h"
#include "core/token_system.h"
#include "core/types.h"

namespace iop {

class GameLogic {
 public:
  void begin(uint32_t now_ms);
  void begin(uint32_t now_ms, const LocalGameParameters& parameters);
  bool update(uint32_t now_ms, const ButtonSnapshot& buttons);
  bool setSubsystemHealth(bool display_ready, bool lora_ready, bool degraded_mode,
                          uint32_t now_ms);
  bool setSelfTestActive(bool active, uint32_t now_ms);

  const LocalNodeStatus& localStatus() const;

  OutputFrame buildOutputFrame() const;
  BuzzerMode buzzerMode() const;
  const SystemEvent& lastEvent() const;

  bool needsBroadcast() const;
  void markBroadcastSent();

 private:
  LocalGameParameters parameters_{};
  bool applyStateMachineResult(const StateTransitionResult& transition, uint32_t now_ms);
  bool dispatchEvent(SystemEventType type, Team team, uint32_t now_ms, uint32_t value = 0);
  bool processButtonEvents(const ButtonSnapshot& buttons, uint32_t now_ms);
  bool processHoldEvents(const ButtonSnapshot& buttons, uint32_t now_ms);

  StateMachine state_machine_;
  TokenSystem token_system_;
  LocalNodeStatus local_status_;
  bool broadcast_pending_ = false;
  SystemEvent last_event_;
};

}  // namespace iop
