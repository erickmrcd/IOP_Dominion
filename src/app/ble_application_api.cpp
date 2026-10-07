#include "app/ble_application_api.h"

namespace iop {
ble::Result executeBleRequest(BleApplicationApi& api, const ble::Request& request,
                             bool authenticated, uint32_t now_ms) {
  auto context = api.bleAccessContext();
  context.authenticated = authenticated;
  const auto policy = ble::canExecuteBleCommand(request.command, context);
  if (policy != ble::Result::Success) return policy;
  switch (request.command) {
    case ble::Command::SetConfig: {
      ble::ConfigDto dto;
      auto result = ble::decodeConfig(request.payload, request.payload_size, dto);
      if (result != ble::Result::Success) return result;
      const auto current = api.bleSnapshot(now_ms);
      MatchConfig next_match;
      config::node::NodeRuntimeConfig next_node;
      result = ble::mapConfig(dto, current.match, current.node, next_match, next_node);
      if (result != ble::Result::Success) return result;
      return api.applyBleConfig(next_match, next_node, dto.name, now_ms);
    }
    case ble::Command::RunSelfTest: return api.runBleSelfTest(now_ms);
    case ble::Command::ClearErrors: return api.clearBleErrors();
    default: return ble::Result::Success;
  }
}
}  // namespace iop
