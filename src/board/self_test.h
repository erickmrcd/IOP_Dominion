#pragma once

#include <stdint.h>

namespace iop {

class Buttons;
class StatusLed;
class Outputs;
class Buzzer;
class DisplayManager;
class SpiBus;
class LoRaManager;
struct BoardBringupResult;

enum class SelfTestStep : uint8_t {
  Idle = 0,
  Display,
  Buttons,
  Outputs,
  SharedSpi,
  LoRa,
  Summary,
  Done,
  Failed,
};

struct SelfTestReport {
  bool display_ok = false;
  bool buttons_ok = false;
  bool outputs_ok = false;
  bool shared_spi_ok = false;
  bool lora_ok = false;
};

class SelfTest {
 public:
  void begin(bool enabled, uint32_t now_ms, const BoardBringupResult& bringup);
  bool active() const;
  bool completed() const;
  SelfTestStep step() const;
  const SelfTestReport& report() const;

  void update(uint32_t now_ms, Buttons& buttons, StatusLed& status_led, Outputs& outputs,
              Buzzer& buzzer, DisplayManager& display, SpiBus& spi_bus, LoRaManager& lora);

 private:
  void advance(SelfTestStep next_step, uint32_t now_ms);

  bool enabled_ = false;
  bool completed_ = false;
  bool blue_seen_ = false;
  bool red_seen_ = false;
  SelfTestStep step_ = SelfTestStep::Idle;
  uint32_t step_since_ms_ = 0;
  SelfTestReport report_{};
};

}  // namespace iop
