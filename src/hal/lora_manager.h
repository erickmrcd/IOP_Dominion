#pragma once

#include <stdint.h>

#include "core/protocol.h"
#include "core/types.h"

namespace iop {

class LoRaManager {
 public:
  bool begin();
  bool sendState(const LocalNodeStatus& status, MessageType message_type, uint32_t now_ms);
  bool pollReceive(StatePacket& packet);
  bool available() const;

 private:
  StatePacket buildPacket(const LocalNodeStatus& status, MessageType message_type,
                          uint32_t now_ms) const;
  bool available_ = false;
};

}  // namespace iop
