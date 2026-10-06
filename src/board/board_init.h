#pragma once

#include <stdint.h>

namespace iop {

class Buttons;
class Outputs;
class Buzzer;
class KeypadManager;
class SpiBus;
class DisplayManager;
class LoRaManager;

struct BoardBringupResult {
  bool serial_ready = false;
  bool buttons_ready = false;
  bool keypad_ready = false;
  bool outputs_ready = false;
  bool buzzer_ready = false;
  bool spi_ready = false;
  bool display_ready = false;
  bool lora_ready = false;
};

class BoardInit {
 public:
  BoardBringupResult begin(Buttons& buttons, KeypadManager& keypad, Outputs& outputs,
                           Buzzer& buzzer, SpiBus& spi_bus, DisplayManager& display_manager,
                           LoRaManager& lora_manager);
};

}  // namespace iop
