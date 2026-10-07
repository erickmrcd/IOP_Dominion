#pragma once

#include <stdint.h>

namespace iop {

class Buttons;
class KeypadManager;
class Outputs;
class Buzzer;
class DisplayManager;
class SpiBus;
class LoRaManager;
struct BoardBringupResult;

struct SelfTestReport {
  bool spi_ok = false;
  bool display_initialized = false;
  bool lora_ok = false;
  bool button1_seen = false;
  bool button2_seen = false;
  bool keypad_seen = false;
  bool ble_checked = false;
  bool ble_initialized = false;
  bool ble_advertising_verified = false;
  bool ble_name_correct = false;
  bool ble_gatt_created = false;
};

class SelfTest {
 public:
  void begin(bool enabled, uint32_t now_ms, const BoardBringupResult& bringup);
  bool active() const;
  bool completed() const;
  const SelfTestReport& report() const;
  void update(uint32_t now_ms, Buttons& buttons, KeypadManager& keypad, Outputs& outputs,
              Buzzer& buzzer, DisplayManager& display, SpiBus& spi_bus, LoRaManager& lora);

 private:
  void select(uint8_t test, uint32_t now_ms, DisplayManager& display,
              Outputs& outputs, Buzzer& buzzer);
  bool enabled_ = false;
  bool completed_ = false;
  bool menu_shown_ = false;
  uint8_t selected_ = 0;
  uint32_t pulse_until_ms_ = 0;
  bool pulse_active_ = false;
  char command_[4]{};
  uint8_t command_length_ = 0;
  bool command_invalid_ = false;
  SelfTestReport report_{};
};

}  // namespace iop
