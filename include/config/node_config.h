#pragma once

#include <stdint.h>

#include "config/game_config.h"
#include "core/types.h"

#ifndef IOP_NODE_ID
#define IOP_NODE_ID 1
#endif

#ifndef IOP_NODE_ROLE
#define IOP_NODE_ROLE 1
#endif

namespace iop::config::node {

struct NodeRuntimeConfig {
  uint8_t node_id;
  NodeRole role;
  const char* build_label;
  const char* visible_name;
  uint32_t lora_frequency_hz;
  int8_t lora_tx_power_dbm;
  uint8_t lora_sync_word;
  uint32_t capture_hold_ms;
  uint32_t neutralize_hold_ms;
  uint32_t token_duration_ms;
  uint16_t total_tokens;
};

constexpr uint8_t kNodeId = IOP_NODE_ID;
constexpr NodeRole kNodeRole = static_cast<NodeRole>(IOP_NODE_ROLE);
constexpr uint8_t kPrimaryPointCount = 3;
constexpr uint8_t kAdminNodeId = 4;

inline NodeRuntimeConfig makeCurrentNodeConfig() {
  NodeRuntimeConfig config{};
  config.node_id = kNodeId;
  config.role = kNodeRole;
  config.lora_frequency_hz = 433000000UL;
  config.lora_tx_power_dbm = 17;
  config.lora_sync_word = 0x34;
  config.capture_hold_ms = game::kDefaultCaptureHoldMs;
  config.neutralize_hold_ms = game::kDefaultNeutralizeHoldMs;
  config.token_duration_ms = game::kDefaultTokenDurationMs;
  config.total_tokens = game::kDefaultTotalTokens;

  switch (kNodeId) {
    case 1:
      config.build_label = "node1";
      config.visible_name = "ALFA";
      break;
    case 2:
      config.build_label = "node2";
      config.visible_name = "BRAVO";
      break;
    case 3:
      config.build_label = "node3";
      config.visible_name = "CHARLIE";
      break;
    case 4:
      config.build_label = "organizer";
      config.visible_name = "ORGANIZER";
      config.role = NodeRole::Admin;
      break;
    default:
      config.build_label = "node-unknown";
      config.visible_name = "UNKNOWN";
      break;
  }

  return config;
}

inline const NodeRuntimeConfig& current() {
  static const NodeRuntimeConfig kCurrent = makeCurrentNodeConfig();
  return kCurrent;
}

inline const char* label() {
  return current().build_label;
}

inline const char* visibleName() {
  return current().visible_name;
}

}  // namespace iop::config::node
