#pragma once

#include <stdint.h>

#include "core/match_config.h"
#include "core/types.h"

namespace iop {

class LocalModeSelector {
 public:
  void begin(bool enabled);
  void open(const MatchConfig& current_config, uint32_t now_ms);
  bool update(uint32_t now_ms, const ButtonSnapshot& buttons);

  bool active() const;
  const MatchConfig& workingConfig() const;
  const ModeSelectorState& state() const;
  bool consumeConfirmedConfig(MatchConfig& out_config);
  void synchronizeConfig(const MatchConfig& config);

 private:
  void cycleMode();
  void cycleActiveNodeCount();
  void moveToField(ModeSelectionField field, uint32_t now_ms);

  bool enabled_ = false;
  bool confirm_pending_ = false;
  MatchConfig working_config_{};
  ModeSelectorState state_{};
};

}  // namespace iop
