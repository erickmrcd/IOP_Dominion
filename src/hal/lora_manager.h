#pragma once

#include <stdint.h>

#include "core/protocol.h"
namespace iop {

class SpiBus;

class LoRaManager {
 public:
  bool begin(SpiBus& spi_bus);
  bool sendPacket(const StatePacket& packet);
  bool sendControlPacket(const OrganizerControlPacket& packet);
  bool pollReceive(StatePacket& packet);
  bool available() const;

 private:
  SpiBus* spi_bus_ = nullptr;
  bool available_ = false;
};

}  // namespace iop
