#include "board/board_init.h"

#include <Arduino.h>

#include "config/app_config.h"
#include "config/feature_flags.h"
#include "hal/buttons.h"
#include "hal/buzzer.h"
#include "hal/display_manager.h"
#include "hal/keypad_manager.h"
#include "hal/lora_manager.h"
#include "hal/outputs.h"
#include "hal/spi_bus.h"

namespace iop {

BoardBringupResult BoardInit::begin(Buttons& buttons, KeypadManager& keypad, Outputs& outputs,
                                    Buzzer& buzzer, SpiBus& spi_bus,
                                    DisplayManager& display_manager,
                                    LoRaManager& lora_manager) {
  BoardBringupResult result;

  if (config::flags::kEnableSerialLog) {
    Serial.begin(config::app::kSerialBaudRate);
    delay(20);
    result.serial_ready = true;
  }

  buttons.begin();
  keypad.begin();
  outputs.begin();
  buzzer.begin();

  result.buttons_ready = true;
  result.keypad_ready = true;
  result.outputs_ready = true;
  result.buzzer_ready = true;

  spi_bus.begin();
  result.spi_ready = spi_bus.available();

  result.display_ready = display_manager.begin(spi_bus);
  result.lora_ready = lora_manager.begin(spi_bus);
  return result;
}

}  // namespace iop
