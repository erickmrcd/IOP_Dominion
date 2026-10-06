#pragma once

#include <stdint.h>

namespace iop::config::pinout {

// Cableado fisico comun a los tres nodos de juego. Cambiar solo por decision de hardware.
constexpr uint8_t PIN_LCD_CS = 15;
constexpr uint8_t PIN_LCD_DC = 4;
constexpr uint8_t PIN_LCD_RST = 5;
constexpr uint8_t PIN_SPI_SCK = 18;
constexpr uint8_t PIN_SPI_MISO = 19;
constexpr uint8_t PIN_SPI_MOSI = 23;
constexpr uint8_t PIN_LORA_CS = 27;
constexpr uint8_t PIN_LORA_RST = 14;
constexpr uint8_t PIN_LORA_DIO0 = 26;
constexpr uint8_t PIN_BUTTON_1 = 32;
constexpr uint8_t PIN_BUTTON_2 = 2;
constexpr uint8_t PIN_LIGHT_GROUP_1 = 16;
constexpr uint8_t PIN_LIGHT_GROUP_2 = 17;
constexpr uint8_t PIN_BUZZER_1 = 25;
constexpr uint8_t PIN_BUZZER_2 = 33;
constexpr uint8_t PIN_KEYPAD_C1 = 13;
constexpr uint8_t PIN_KEYPAD_C2 = 21;
constexpr uint8_t PIN_KEYPAD_C3 = 22;
constexpr uint8_t PIN_KEYPAD_R1 = 34;
constexpr uint8_t PIN_KEYPAD_R2 = 35;
constexpr uint8_t PIN_KEYPAD_R3 = 36;
constexpr uint8_t PIN_KEYPAD_R4 = 39;

}  // namespace iop::config::pinout
