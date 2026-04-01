#include "board/board_init.h"

#include <Arduino.h>

#include "config/app_config.h"
#include "config/feature_flags.h"
#include "hal/display_manager.h"
#include "hal/lora_manager.h"
#include "hal/spi_bus.h"
#include "hal/touch_input.h"

namespace iop {

BoardBringupResult BoardInit::begin(SpiBus& spi_bus, DisplayManager& display_manager,
                                    TouchInput& touch_input, LoRaManager& lora_manager) {
  BoardBringupResult result;

  if (config::flags::kEnableSerialLog) {
    Serial.begin(config::app::kSerialBaudRate);
    delay(20);
    result.serial_ready = true;
  }

  spi_bus.begin();
  result.spi_ready = spi_bus.available();
  result.display_ready = display_manager.begin(spi_bus);
  result.touch_ready = touch_input.begin();
  result.lora_ready = lora_manager.begin(spi_bus);
  return result;
}

}  // namespace iop
