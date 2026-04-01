#pragma once

#include <stdint.h>

namespace iop {

class SpiBus;
class DisplayManager;
class TouchInput;
class LoRaManager;

struct BoardBringupResult {
  bool serial_ready = false;
  bool buttons_ready = false;
  bool status_led_ready = false;
  bool outputs_ready = false;
  bool buzzer_ready = false;
  bool spi_ready = false;
  bool display_ready = false;
  bool touch_ready = false;
  bool lora_ready = false;
};

class BoardInit {
 public:
  BoardBringupResult begin(SpiBus& spi_bus, DisplayManager& display_manager, TouchInput& touch_input,
                           LoRaManager& lora_manager);
};

}  // namespace iop
