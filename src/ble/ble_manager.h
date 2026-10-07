#pragma once
#include <stdint.h>

namespace iop {
class BleApplicationApi;
namespace ble {
struct Health {
  bool initialized = false;
  bool advertising = false;
  bool advertising_verified = false;
  bool name_correct = false;
  bool gatt_created = false;
  bool connected = false;
  bool queue_overflow = false;
};
// NimBLE and FreeRTOS are private to the ESP32 implementation.
class BleManager {
 public:
  bool begin(uint8_t node_id);
  void update(BleApplicationApi& application, uint32_t now_ms);
  Health health() const;
  void clearTransientErrors();
 private:
  struct Impl;
  Impl* impl_ = nullptr;
};
}  // namespace ble
}  // namespace iop
