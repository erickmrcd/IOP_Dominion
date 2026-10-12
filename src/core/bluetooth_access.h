#pragma once

#include <stdint.h>
#include <string.h>
#include "core/runtime_settings.h"

namespace iop {

class BluetoothAccess {
 public:
  void disconnect() { authenticated_ = false; }
  bool authenticated() const { return authenticated_; }
  const char* authenticate(const char* pin, const RuntimeSettings& settings, uint32_t now_ms) {
    authenticated_ = false;
    if (failed_attempts_ >= 5 && now_ms - last_failure_ms_ < 30000) return "RATE_LIMIT";
    if (failed_attempts_ >= 5) failed_attempts_ = 0;
    if (strcmp(pin, settings.admin_pin) != 0) {
      ++failed_attempts_;
      last_failure_ms_ = now_ms;
      return "AUTH";
    }
    failed_attempts_ = 0;
    authenticated_ = true;
    return nullptr;
  }
 private:
  bool authenticated_ = false;
  uint8_t failed_attempts_ = 0;
  uint32_t last_failure_ms_ = 0;
};

inline const char* configurationEditError(bool service_active, bool locked, bool controls_held,
                                          ControlState capture_state, bool downloading) {
  if (locked) return "LOCKED";
  if (service_active) return "LOCAL_MENU";
  if (controls_held || downloading || isProgressState(capture_state) ||
      capture_state == ControlState::SIGNALING_CAPTURE_COMPLETE) return "BUSY";
  return nullptr;
}

}  // namespace iop
