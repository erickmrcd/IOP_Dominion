#pragma once
#include "ble/ble_access_policy.h"

namespace iop {
class BleApplicationApi {
 public:
  virtual ~BleApplicationApi() = default;
  virtual ble::Snapshot bleSnapshot(uint32_t now_ms) const = 0;
  virtual ble::AccessContext bleAccessContext() const = 0;
  virtual ble::Result applyBleConfig(const MatchConfig& match,
                                    const config::node::NodeRuntimeConfig& node,
                                    const char* name, uint32_t now_ms) = 0;
  virtual ble::Result runBleSelfTest(uint32_t now_ms) = 0;
  virtual ble::Result clearBleErrors() = 0;
};

// Normal runtime only. No dependency on NimBLE, Arduino, UI or HAL.
ble::Result executeBleRequest(BleApplicationApi& api, const ble::Request& request,
                             bool authenticated, uint32_t now_ms);
}  // namespace iop
