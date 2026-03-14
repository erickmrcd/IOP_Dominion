#include "hal/lora_manager.h"

#include <SPI.h>
#include <LoRa.h>

#include "config/hardware_config.h"
#include "core/constants.h"

namespace iop {

bool LoRaManager::begin() {
  SPI.begin();
  LoRa.setPins(config::hardware::kLoRaSsPin, config::hardware::kLoRaResetPin,
               config::hardware::kLoRaDio0Pin);

  initialized_ = LoRa.begin(config::hardware::kLoRaFrequencyHz);
  return initialized_;
}

bool LoRaManager::sendState(const LocalNodeStatus& status, const MessageType message_type,
                            const uint32_t now_ms) {
  if (!initialized_) {
    return false;
  }

  LoRaPacket packet = buildPacket(status, message_type, now_ms);

  LoRa.beginPacket();
  LoRa.write(reinterpret_cast<const uint8_t*>(&packet), sizeof(packet));
  const bool ok = LoRa.endPacket() == 1;
  return ok;
}

bool LoRaManager::pollReceive(LoRaPacket& packet) {
  if (!initialized_) {
    return false;
  }

  const int packet_size = LoRa.parsePacket();
  if (packet_size <= 0) {
    return false;
  }

  if (packet_size != static_cast<int>(sizeof(LoRaPacket))) {
    while (LoRa.available()) {
      LoRa.read();
    }
    return false;
  }

  uint8_t* buffer = reinterpret_cast<uint8_t*>(&packet);
  for (size_t i = 0; i < sizeof(LoRaPacket); ++i) {
    if (!LoRa.available()) {
      return false;
    }
    buffer[i] = static_cast<uint8_t>(LoRa.read());
  }

  if (packet.protocol_version != constants::kProtocolVersion) {
    return false;
  }

  return packet.checksum == computeChecksum(packet);
}

LoRaPacket LoRaManager::buildPacket(const LocalNodeStatus& status, const MessageType message_type,
                                    const uint32_t now_ms) const {
  LoRaPacket packet{};
  packet.protocol_version = constants::kProtocolVersion;
  packet.node_id = status.node_id;
  packet.role = static_cast<uint8_t>(status.role);
  packet.message_type = static_cast<uint8_t>(message_type);
  packet.owner_state = static_cast<uint8_t>(status.owner);
  packet.control_state = static_cast<uint8_t>(status.state);
  packet.active_team = static_cast<uint8_t>(status.active_team);
  packet.capture_progress = status.capture_progress_percent;
  packet.token_count = status.token_count;
  packet.logical_tick = status.logical_tick;
  packet.uptime_ms = now_ms;
  packet.checksum = computeChecksum(packet);
  return packet;
}

uint8_t LoRaManager::computeChecksum(const LoRaPacket& packet) const {
  const uint8_t* buffer = reinterpret_cast<const uint8_t*>(&packet);
  uint8_t checksum = 0;

  for (size_t i = 0; i < sizeof(LoRaPacket) - 1U; ++i) {
    checksum ^= buffer[i];
  }

  return checksum;
}

}  // namespace iop
