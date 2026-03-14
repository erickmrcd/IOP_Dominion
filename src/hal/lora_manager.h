#pragma once

#include <stdint.h>

#include "core/types.h"

namespace iop {

class LoRaManager {
 public:
  bool begin();
  bool sendState(const LocalNodeStatus& status, MessageType message_type, uint32_t now_ms);
  bool pollReceive(LoRaPacket& packet);

 private:
  LoRaPacket buildPacket(const LocalNodeStatus& status, MessageType message_type,
                         uint32_t now_ms) const;
  uint8_t computeChecksum(const LoRaPacket& packet) const;
  bool initialized_ = false;
};

}  // namespace iop

