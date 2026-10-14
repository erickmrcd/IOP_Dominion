#include "hal/bluetooth_manager.h"

#include <stdio.h>
#include "config/feature_flags.h"

#if IOP_ENABLE_BLUETOOTH
#include <BluetoothSerial.h>
#include <atomic>
namespace {
BluetoothSerial serial_bt;
std::atomic<uint32_t> connection_session{0};
constexpr size_t kReceiveRingSize = 8192;
uint8_t receive_ring[kReceiveRingSize]{};
std::atomic<uint32_t> receive_head{0};
std::atomic<uint32_t> receive_tail{0};
std::atomic<bool> receive_overrun{false};
void onBluetoothData(const uint8_t* bytes, size_t length) {
  uint32_t head = receive_head.load();
  for (size_t i = 0; i < length; ++i) {
    if (head - receive_tail.load() >= kReceiveRingSize) {
      receive_overrun.store(true);
      break;
    }
    receive_ring[head++ % kReceiveRingSize] = bytes[i];
    receive_head.store(head);
  }
}
void onBluetoothEvent(esp_spp_cb_event_t event, esp_spp_cb_param_t*) {
  if (event == ESP_SPP_SRV_OPEN_EVT || event == ESP_SPP_CLOSE_EVT) {
    receive_tail.store(receive_head.load());
    receive_overrun.store(false);
    ++connection_session;
  }
}
}
#endif

namespace iop {

uint32_t BluetoothManager::session() const {
#if IOP_ENABLE_BLUETOOTH
  return connection_session.load();
#else
  return 0;
#endif
}

bool BluetoothManager::begin(const uint8_t node_id) {
#if IOP_ENABLE_BLUETOOTH
  char name[32];
  snprintf(name, sizeof(name), "%s-%u", config::bluetooth::kDeviceNamePrefix, node_id);
  serial_bt.register_callback(onBluetoothEvent);
  serial_bt.onData(onBluetoothData);
  serial_bt.enableSSP();
  // La API de Arduino 2 exige String en begin; el protocolo usa buffers fijos.
  ready_ = serial_bt.begin(name);
#else
  (void)node_id;
#endif
  return ready_;
}

void BluetoothManager::update(const uint32_t now_ms) {
#if IOP_ENABLE_BLUETOOTH
  if (!ready_) return;
  const uint32_t generation = connection_session.load();
  const bool client = serial_bt.hasClient();
  if (generation != session_ || client != connected_) {
    session_ = generation;
    connected_ = client;
    rx_.reset();
    frame_consumed_ = false;
    tx_length_ = tx_offset_ = 0;
    // Descartar comandos incompletos de una conexion anterior.
    if (!client) receive_tail.store(receive_head.load());
  }
  rx_.expire(now_ms);
  if (connected_ && tx_offset_ < tx_length_) {
    const size_t remaining = tx_length_ - tx_offset_;
    const size_t count = remaining < config::bluetooth::kWriteChunkBytes
                             ? remaining : config::bluetooth::kWriteChunkBytes;
    tx_offset_ += serial_bt.write(reinterpret_cast<const uint8_t*>(tx_ + tx_offset_), count);
    if (tx_offset_ == tx_length_) tx_length_ = tx_offset_ = 0;
  }
#else
  (void)now_ms;
#endif
}

bool BluetoothManager::readFrame(const uint32_t now_ms) {
#if IOP_ENABLE_BLUETOOTH
  if (!canRespond()) return false;
  if (frame_consumed_) { rx_.reset(); frame_consumed_ = false; }
  if (receive_overrun.exchange(false)) {
    receive_tail.store(receive_head.load());
    rx_.push('\0', now_ms);
  }
  for (size_t count = 0; count < config::bluetooth::kReadBudgetBytes; ++count) {
    if (connection_session.load() != session_) { rx_.reset(); return false; }
    uint32_t tail = receive_tail.load();
    if (tail == receive_head.load()) break;
    const char byte = static_cast<char>(receive_ring[tail % kReceiveRingSize]);
    if (!receive_tail.compare_exchange_strong(tail, tail + 1)) continue;
    if (rx_.push(byte, now_ms)) {
      frame_consumed_ = true;
      return true;
    }
  }
  return false;
#else
  (void)now_ms;
  return false;
#endif
}

void BluetoothManager::sendResponse(const size_t length) {
  if (!canRespond() || length == 0 || length > config::bluetooth::kMaxFrameBytes) return;
  tx_[length] = '\n';
  tx_length_ = length + 1;
  tx_offset_ = 0;
}

}  // namespace iop
