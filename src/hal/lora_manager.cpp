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

  statistics_ = LoRaStatistics{};
  if (!config::flags::kEnableLoRa || !spi_bus.available() ||
      (config::node::kFieldProfile && config::node::current().node_id == 0)) {
    available_ = false;
    return false;
  }

  spi_bus_->prepare(SpiDevice::LoRa);
  LoRa.setSPI(spi_bus_->raw());
  LoRa.setPins(config::pinout::PIN_LORA_CS, config::pinout::PIN_LORA_RST,
               config::pinout::PIN_LORA_DIO0);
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

bool LoRaManager::sendPacket(const StatePacket& packet) {
  if (!available_ || spi_bus_ == nullptr) {
    ++statistics_.tx_failed;
    return false;
  }

  spi_bus_->prepare(SpiDevice::LoRa);
  if (LoRa.beginPacket() != 1) {
    ++statistics_.tx_failed;
    LoRa.receive();
    spi_bus_->release();
    return false;
  }
  LoRa.write(reinterpret_cast<const uint8_t*>(&packet), sizeof(packet));
  const bool sent = (LoRa.endPacket() == 1);
  if (sent) ++statistics_.tx_ok;
  else ++statistics_.tx_failed;
  LoRa.receive();
  spi_bus_->release();
  return sent;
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
    ++statistics_.rx_rejected;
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
      ++statistics_.rx_rejected;
      LoRa.receive();
      spi_bus_->release();
      return false;
    }
    raw[i] = static_cast<uint8_t>(LoRa.read());
  }

  const bool valid = validatePacket(packet) && packet.node_id >= 1U &&
                     packet.node_id <= constants::kMaxNetworkNodes;
  if (valid) {
    auto& signal = statistics_.peers[remoteIndexFromNodeId(packet.node_id)];
    ++signal.received;
    signal.rssi = LoRa.packetRssi();
    signal.snr = LoRa.packetSnr();
  } else ++statistics_.rx_rejected;
  LoRa.receive();
  spi_bus_->release();
  return valid;
}

bool LoRaManager::available() const {
  return available_;
}

}  // namespace iop
