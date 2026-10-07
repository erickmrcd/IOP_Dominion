#include "ble/ble_access_policy.h"

namespace iop::ble {
Result canExecuteBleCommand(Command command, const AccessContext& c) {
  switch (command) {
    case Command::GetStatus: case Command::GetConfig: case Command::RequestSnapshot:
      return Result::Success;
    case Command::GetDiagnostics:
      return c.diagnostics_enabled ? Result::Success : Result::Unsupported;
    case Command::RestartSubsystem: case Command::EnterMaintenance: case Command::ExitMaintenance:
      return Result::Unsupported;
    case Command::SetConfig:
      if (!c.config_writes_enabled) return Result::Unsupported;
      break;
    case Command::RunSelfTest:
      if (!c.diagnostics_enabled) return Result::Unsupported;
      break;
    case Command::ClearErrors: break;
    default: return Result::Unsupported;
  }
  if (c.security_enabled && !c.authenticated) return Result::Rejected;
  if (c.match_active || !c.physically_unlocked || c.mode == AccessMode::Monitor ||
      c.config_locked || c.organizer_present) return Result::ForbiddenState;
  return Result::Success;
}
}  // namespace iop::ble
