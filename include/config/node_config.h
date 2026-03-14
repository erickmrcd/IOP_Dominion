#pragma once

#include <stdint.h>

#include "core/types.h"

#ifndef IOP_NODE_ID
#define IOP_NODE_ID 1
#endif

#ifndef IOP_NODE_ROLE
#define IOP_NODE_ROLE 1
#endif

namespace iop::config::node {

constexpr uint8_t kNodeId = IOP_NODE_ID;
constexpr NodeRole kNodeRole = static_cast<NodeRole>(IOP_NODE_ROLE);
constexpr uint8_t kPrimaryPointCount = 3;
constexpr uint8_t kAdminNodeId = 4;

inline const char* label() {
  switch (kNodeId) {
    case 1:
      return "NODE-1";
    case 2:
      return "NODE-2";
    case 3:
      return "NODE-3";
    case 4:
      return "ADMIN";
    default:
      return "NODE-?";
  }
}

}  // namespace iop::config::node
