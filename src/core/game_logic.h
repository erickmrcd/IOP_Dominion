#pragma once

#include <stddef.h>
#include <stdint.h>

#include "core/events.h"
#include "core/state_machine.h"
#include "core/token_system.h"
#include "core/types.h"

namespace iop {

enum class CaptureControls : uint8_t { Exclusive, AllowChallenge };

class GameLogic {
 public:
  void begin(uint32_t now_ms);
  void begin(uint32_t now_ms, const LocalGameParameters& parameters, Team owner = Team::None,
             CaptureControls controls = CaptureControls::Exclusive);
  bool update(uint32_t now_ms, const ButtonSnapshot& buttons, uint16_t token_floor = 0,
              bool capture_enabled = true);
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
  CaptureControls capture_controls_ = CaptureControls::Exclusive;
  bool applyStateMachineResult(const StateTransitionResult& transition, uint32_t now_ms);
  bool dispatchEvent(SystemEventType type, Team team, uint32_t now_ms, uint32_t value = 0);
  bool processButtonEvents(const ButtonSnapshot& buttons, uint32_t now_ms);
  bool processHoldEvents(const ButtonSnapshot& buttons, uint32_t now_ms);

  StateMachine state_machine_;
  TokenSystem token_system_;
  LocalNodeStatus local_status_;
  bool broadcast_pending_ = false;
  bool capture_wait_release_ = false;
  SystemEvent last_event_;
};

}  // namespace iop
