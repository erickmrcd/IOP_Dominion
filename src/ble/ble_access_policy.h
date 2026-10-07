#pragma once
#include "ble/ble_protocol.h"

namespace iop::ble {
struct AccessContext {
  AccessMode mode = AccessMode::Monitor;
  bool match_active = true;
  bool physically_unlocked = false;
  bool config_locked = false;
  bool organizer_present = false;
  bool authenticated = false;
  bool config_writes_enabled = config::ble::kConfigWrites;
  bool diagnostics_enabled = config::ble::kDiagnostics;
  bool security_enabled = config::ble::kSecurity;
};
Result canExecuteBleCommand(Command command, const AccessContext& context);
}  // namespace iop::ble
