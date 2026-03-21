#pragma once

#include <stdint.h>

namespace iop {

class Buttons;
class StatusLed;
class Outputs;
class Buzzer;
class SpiBus;
class DisplayManager;
class LoRaManager;

struct BoardBringupResult {
  bool serial_ready = false;
  bool buttons_ready = false;
  bool status_led_ready = false;
  bool outputs_ready = false;
  bool buzzer_ready = false;
  bool spi_ready = false;
  bool display_ready = false;
  bool lora_ready = false;
};

class BoardInit {
 public:
  void earlyPinsSafeState() const;
  BoardBringupResult begin(Buttons& buttons, StatusLed& status_led, Outputs& outputs,
                           Buzzer& buzzer, SpiBus& spi_bus, DisplayManager& display_manager,
                           LoRaManager& lora_manager);
};

}  // namespace iop
