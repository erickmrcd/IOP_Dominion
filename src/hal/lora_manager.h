#pragma once

#include <stdint.h>

#include "core/protocol.h"
#include "core/types.h"

namespace iop {

class SpiBus;

class LoRaManager {
 public:
  bool begin(SpiBus& spi_bus);
  bool sendState(const LocalNodeStatus& status, MessageType message_type, uint32_t now_ms);
  bool sendSelfTestPing(uint32_t now_ms);
  bool pollReceive(StatePacket& packet);
  bool available() const;

 private:
  SpiBus* spi_bus_ = nullptr;
  bool available_ = false;
};

}  // namespace iop
