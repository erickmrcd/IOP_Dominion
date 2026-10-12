#pragma once

#include <stdint.h>

namespace iop::config::pinout {

// Cableado confirmado por esquema del usuario el 2026-10-09.
// Prueba de bancada 2026-10-10: C3/GPIO32 y R2/GPIO33 por decision del usuario.
// BUZZER_2 sin pin: desconectar su driver de GPIO33 antes de la prueba.
// Pendientes las doce teclas, el arranque y el recableado de otros nodos.
// Comun a los nodos de juego; cambiar solo por decision de hardware.
constexpr uint8_t PIN_LCD_CS = 15;
constexpr uint8_t PIN_LCD_DC = 4;
constexpr uint8_t PIN_LCD_RST = 5;
constexpr uint8_t PIN_SPI_SCK = 18;
constexpr uint8_t PIN_SPI_MISO = 19;
constexpr uint8_t PIN_SPI_MOSI = 23;
constexpr uint8_t PIN_LORA_CS = 27;
constexpr uint8_t PIN_LORA_RST = 14;
constexpr uint8_t PIN_LORA_DIO0 = 26;
constexpr uint8_t PIN_BUTTON_1 = 36;
constexpr uint8_t PIN_BUTTON_2 = 39;
constexpr uint8_t PIN_LIGHT_GROUP_1 = 16;
constexpr uint8_t PIN_LIGHT_GROUP_2 = 17;
constexpr uint8_t PIN_BUZZER_1 = 25;
constexpr uint8_t PIN_UNUSED = UINT8_MAX;
constexpr uint8_t PIN_BUZZER_2 = PIN_UNUSED;
constexpr uint8_t PIN_KEYPAD_C1 = 34;
constexpr uint8_t PIN_KEYPAD_C2 = 35;
constexpr uint8_t PIN_KEYPAD_C3 = 32;
constexpr uint8_t PIN_KEYPAD_R1 = 13;
constexpr uint8_t PIN_KEYPAD_R2 = 33;
constexpr uint8_t PIN_KEYPAD_R3 = 21;
constexpr uint8_t PIN_KEYPAD_R4 = 22;

}  // namespace iop::config::pinout
