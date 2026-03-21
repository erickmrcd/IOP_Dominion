#include "hal/lora_manager.h"

#include <LoRa.h>

#include "config/feature_flags.h"
#include "config/hardware_config.h"
#include "config/node_config.h"
#include "config/pinout_config.h"
#include "hal/spi_bus.h"

namespace iop {

bool LoRaManager::begin(SpiBus& spi_bus) {
  spi_bus_ = &spi_bus;

  if (!config::flags::kEnableLoRa) {
    available_ = false;
    return false;
  }

  spi_bus_->prepare(SpiDevice::LoRa);
  LoRa.setSPI(spi_bus_->raw());
  LoRa.setPins(config::pinout::kLoRaCsPin, config::pinout::kLoRaResetPin,
               config::pinout::kLoRaDio0Pin);
  LoRa.setSPIFrequency(config::hardware::kLoRaSpiHz);

  available_ = (LoRa.begin(config::node::current().lora_frequency_hz) == 1);
  if (available_) {
    LoRa.setTxPower(config::node::current().lora_tx_power_dbm);
    LoRa.setSyncWord(config::node::current().lora_sync_word);
    LoRa.setSignalBandwidth(config::hardware::kLoRaSignalBandwidthHz);
    LoRa.setSpreadingFactor(config::hardware::kLoRaSpreadingFactor);
    LoRa.setCodingRate4(config::hardware::kLoRaCodingRateDenominator);
    LoRa.enableCrc();
    LoRa.receive();
  }

  spi_bus_->release();
  return available_;
}

bool LoRaManager::sendState(const LocalNodeStatus& status, const MessageType message_type,
                            const uint32_t now_ms) {
  if (!available_ || spi_bus_ == nullptr) {
    return false;
  }

  const StatePacket packet = makeStatePacket(status, message_type, now_ms);

  spi_bus_->prepare(SpiDevice::LoRa);
  LoRa.beginPacket();
  LoRa.write(reinterpret_cast<const uint8_t*>(&packet), sizeof(packet));
  const bool sent = (LoRa.endPacket() == 1);
  LoRa.receive();
  spi_bus_->release();
  return sent;
}

bool LoRaManager::sendSelfTestPing(const uint32_t now_ms) {
  LocalNodeStatus status{};
  status.node_id = config::node::current().node_id;
  status.role = config::node::current().role;
  status.state = ControlState::NEUTRAL_IDLE;
  status.logical_tick = 1;
  status.lora_ready = available_;
  status.self_test_active = true;
  return sendState(status, MessageType::SELF_TEST_PING, now_ms);
}

bool LoRaManager::pollReceive(StatePacket& packet) {
  if (!available_ || spi_bus_ == nullptr) {
    return false;
  }

  spi_bus_->prepare(SpiDevice::LoRa);
  const int packet_size = LoRa.parsePacket();
  if (packet_size <= 0) {
    spi_bus_->release();
    return false;
  }

  if (packet_size != static_cast<int>(sizeof(StatePacket))) {
    while (LoRa.available()) {
      LoRa.read();
    }
    LoRa.receive();
    spi_bus_->release();
    return false;
  }

  uint8_t* raw = reinterpret_cast<uint8_t*>(&packet);
  for (size_t i = 0; i < sizeof(StatePacket); ++i) {
    if (!LoRa.available()) {
      spi_bus_->release();
      return false;
    }
    raw[i] = static_cast<uint8_t>(LoRa.read());
  }

  LoRa.receive();
  spi_bus_->release();
  return validatePacket(packet);
}

bool LoRaManager::available() const {
  return available_;
}

}  // namespace iop
