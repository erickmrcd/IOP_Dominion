#include "hal/lora_manager.h"

#include <SPI.h>
#include <LoRa.h>

#include "config/hardware_config.h"
#include "config/pinout_config.h"

namespace iop {

bool LoRaManager::begin() {
  digitalWrite(config::pinout::kDisplayCsPin, HIGH);
  LoRa.setPins(config::pinout::kLoRaCsPin, config::pinout::kLoRaResetPin,
               config::pinout::kLoRaDio0Pin);
  LoRa.setSPIFrequency(config::hardware::kLoRaSpiHz);
  available_ = LoRa.begin(config::hardware::kLoRaFrequencyHz);
  return available_;
}

bool LoRaManager::sendState(const LocalNodeStatus& status, const MessageType message_type,
                            const uint32_t now_ms) {
  if (!available_) {
    return false;
  }

  digitalWrite(config::pinout::kDisplayCsPin, HIGH);
  const StatePacket packet = buildPacket(status, message_type, now_ms);

  LoRa.beginPacket();
  LoRa.write(reinterpret_cast<const uint8_t*>(&packet), sizeof(packet));
  return LoRa.endPacket() == 1;
}

bool LoRaManager::pollReceive(StatePacket& packet) {
  if (!available_) {
    return false;
  }

  digitalWrite(config::pinout::kDisplayCsPin, HIGH);
  const int packet_size = LoRa.parsePacket();
  if (packet_size <= 0) {
    return false;
  }

  if (packet_size != static_cast<int>(sizeof(StatePacket))) {
    while (LoRa.available()) {
      LoRa.read();
    }
    return false;
  }

  uint8_t* raw = reinterpret_cast<uint8_t*>(&packet);
  for (size_t i = 0; i < sizeof(StatePacket); ++i) {
    if (!LoRa.available()) {
      return false;
    }
    raw[i] = static_cast<uint8_t>(LoRa.read());
  }

  return validatePacket(packet);
}

bool LoRaManager::available() const {
  return available_;
}

StatePacket LoRaManager::buildPacket(const LocalNodeStatus& status,
                                     const MessageType message_type,
                                     const uint32_t now_ms) const {
  StatePacket packet{};
  packet.protocol_version = constants::kProtocolVersion;
  packet.message_type = static_cast<uint8_t>(message_type);
  packet.node_id = status.node_id;
  packet.node_role = static_cast<uint8_t>(status.role);
  packet.owner_state = static_cast<uint8_t>(status.owner);
  packet.control_state = static_cast<uint8_t>(status.state);
  packet.active_team = static_cast<uint8_t>(status.active_team);
  packet.capture_progress = status.capture_progress_percent;
  packet.token_count = status.token_count;
  packet.logical_tick = status.logical_tick;
  packet.uptime_ms = now_ms;
  packet.flags = makeProtocolFlags(status);
  packet.checksum = computeChecksum(packet);
  return packet;
}

}  // namespace iop
