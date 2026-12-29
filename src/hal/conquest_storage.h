#pragma once

#include "core/local_relay.h"

namespace iop {
class ConquestStorage {
 public:
  static bool load(ConquestRecord& record);
  static bool save(const ConquestRecord& record);
};
}  // namespace iop
