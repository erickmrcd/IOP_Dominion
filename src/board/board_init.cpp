#include "board/board_init.h"

#include <Arduino.h>

#include "config/app_config.h"
#include "config/feature_flags.h"
#include "config/hardware_config.h"
#include "config/pinout_config.h"
#include "hal/buttons.h"
#include "hal/buzzer.h"
#include "hal/display_manager.h"
#include "hal/lora_manager.h"
#include "hal/outputs.h"
#include "hal/spi_bus.h"
#include "hal/status_led.h"

namespace iop {

void BoardInit::earlyPinsSafeState() const {
  const uint8_t off_level = config::hardware::kOutputsActiveHigh ? LOW : HIGH;

  pinMode(config::pinout::kDisplayCsPin, OUTPUT);
  pinMode(config::pinout::kLoRaCsPin, OUTPUT);
  pinMode(config::pinout::kDisplayResetPin, OUTPUT);
  pinMode(config::pinout::kLoRaResetPin, OUTPUT);
  pinMode(config::pinout::kOutputLedBluePin, OUTPUT);
  pinMode(config::pinout::kOutputLedRedPin, OUTPUT);
  pinMode(config::pinout::kOutputBuzzerPin, OUTPUT);
  pinMode(config::pinout::kOutputReservedBlueButtonPin, OUTPUT);
  pinMode(config::pinout::kOutputReservedRedButtonPin, OUTPUT);
  pinMode(config::pinout::kOutputReservedBlueAreaPin, OUTPUT);
  pinMode(config::pinout::kOutputReservedRedAreaPin, OUTPUT);

  digitalWrite(config::pinout::kDisplayCsPin, HIGH);
  digitalWrite(config::pinout::kLoRaCsPin, HIGH);
  digitalWrite(config::pinout::kDisplayResetPin, HIGH);
  digitalWrite(config::pinout::kLoRaResetPin, HIGH);
  digitalWrite(config::pinout::kOutputLedBluePin, off_level);
  digitalWrite(config::pinout::kOutputLedRedPin, off_level);
  digitalWrite(config::pinout::kOutputBuzzerPin, off_level);
  digitalWrite(config::pinout::kOutputReservedBlueButtonPin, off_level);
  digitalWrite(config::pinout::kOutputReservedRedButtonPin, off_level);
  digitalWrite(config::pinout::kOutputReservedBlueAreaPin, off_level);
  digitalWrite(config::pinout::kOutputReservedRedAreaPin, off_level);
}

BoardBringupResult BoardInit::begin(Buttons& buttons, StatusLed& status_led, Outputs& outputs,
                                    Buzzer& buzzer, SpiBus& spi_bus,
                                    DisplayManager& display_manager,
                                    LoRaManager& lora_manager) {
  BoardBringupResult result;

  if (config::flags::kEnableSerialLog) {
    Serial.begin(config::app::kSerialBaudRate);
    delay(20);
    result.serial_ready = true;
  }

  earlyPinsSafeState();
  buttons.begin();
  status_led.begin();
  outputs.begin();
  buzzer.begin();

  result.buttons_ready = true;
  result.status_led_ready = true;
  result.outputs_ready = true;
  result.buzzer_ready = true;

  spi_bus.begin();
  result.spi_ready = spi_bus.available();

  result.display_ready = display_manager.begin(spi_bus);
  result.lora_ready = lora_manager.begin(spi_bus);
  return result;
}

}  // namespace iop
