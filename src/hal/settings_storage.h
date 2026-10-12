#pragma once

#include "config/bluetooth_config.h"
#include "core/runtime_settings.h"

namespace iop {

class SettingsStorage {
 public:
  bool load(RuntimeSettings& settings);
  bool save(const RuntimeSettings& settings);
 private:
  char buffer_[config::bluetooth::kMaxFrameBytes + 1]{};
};

}  // namespace iop
