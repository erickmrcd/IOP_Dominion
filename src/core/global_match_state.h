#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

class GlobalMatchStateModel {
 public:
  void begin();
  bool update(const GlobalMatchState& engine_state, const NetworkHealthSummary& network_summary,
              const NodeRegistrySummary& registry_summary,
              const ControlSessionSnapshot& session_snapshot);

  const GlobalMatchState& state() const;

 private:
  GlobalMatchState state_{};
};

}  // namespace iop
