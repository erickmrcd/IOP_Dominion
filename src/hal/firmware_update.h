#pragma once

#include "config/feature_flags.h"
#if IOP_ENABLE_BLUETOOTH
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
#include "core/bluetooth_protocol.h"

namespace iop {
class FirmwareUpdate {
 public:
  static const char* profile();
  bool active() const { return partition_ != nullptr; }
  bool restarting() const { return restarting_; }
  const char* process(const BluetoothCommand& command, uint32_t now);
  void update(uint32_t now);
  void abort();

 private:
  const char* begin(const BluetoothCommand& command);
  const char* write(const BluetoothCommand& command);
  const char* finish();
  const esp_partition_t* partition_ = nullptr;
  esp_ota_handle_t handle_{};
  mbedtls_sha256_context hash_{};
  uint8_t expected_hash_[32]{};
  uint32_t size_ = 0, received_ = 0, last_activity_ = 0;
  bool restarting_ = false;
};
}
#endif
