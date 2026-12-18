#pragma once

#include <stdint.h>

#include "core/protocol.h"
namespace iop {

class SpiBus;

struct LoRaPeerSignal {
  uint32_t received = 0;
  int16_t rssi = 0;
  float snr = 0;
};

struct LoRaStatistics {
  uint32_t tx_ok = 0;
  uint32_t tx_failed = 0;
  uint32_t rx_rejected = 0;
  LoRaPeerSignal peers[constants::kMaxNetworkNodes]{};
};

class LoRaManager {
 public:
  bool begin(SpiBus& spi_bus);
  bool sendPacket(const StatePacket& packet);
  bool pollReceive(StatePacket& packet);
  bool available() const;
  const LoRaStatistics& statistics() const { return statistics_; }

 private:
  SpiBus* spi_bus_ = nullptr;
  bool available_ = false;
  LoRaStatistics statistics_{};
};

}  // namespace iop
