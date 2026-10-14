#include "hal/keypad_manager.h"

#include <Arduino.h>

#include "config/hardware_config.h"
#include "config/pinout_config.h"

namespace iop {
namespace {

constexpr uint8_t kColumnPins[3] = {config::pinout::PIN_KEYPAD_C1,
                                  config::pinout::PIN_KEYPAD_C2,
                                  config::pinout::PIN_KEYPAD_C3};
constexpr uint8_t kRowPins[4] = {config::pinout::PIN_KEYPAD_R1,
                               config::pinout::PIN_KEYPAD_R2,
                               config::pinout::PIN_KEYPAD_R3,
                               config::pinout::PIN_KEYPAD_R4};
// Keymap 4x3 convencional. Cambiar aqui si el orden fisico difiere.
constexpr char kKeys[4][3] = {{'1', '2', '3'}, {'4', '5', '6'},
                              {'7', '8', '9'}, {'*', '0', '#'}};
constexpr uint32_t kRowScanIntervalMs = 5;

}  // namespace

void KeypadManager::begin() {
  head_ = tail_ = row_ = 0;
  last_scan_ms_ = 0;
  for (uint8_t row = 0; row < kRows; ++row) {
    for (uint8_t column = 0; column < kCols; ++column) {
      raw_[row][column] = stable_[row][column] = false;
      changed_ms_[row][column] = 0;
    }
  }
  // C1/C2 GPIO34/35 solo admiten INPUT y necesitan pull-up externo.
  // C3 GPIO32 admite pull-up interno. Ninguna columna se conduce.
  for (const uint8_t column : kColumnPins) {
    pinMode(column, column == config::pinout::PIN_KEYPAD_C3 ? INPUT_PULLUP : INPUT);
  }
  for (const uint8_t row : kRowPins) {
    pinMode(row, INPUT);
    digitalWrite(row, LOW);  // Precargar la salida sin conducir todavia.
  }
}

void KeypadManager::update(const uint32_t now_ms) {
  if (last_scan_ms_ != 0 && now_ms - last_scan_ms_ < kRowScanIntervalMs) return;
  last_scan_ms_ = now_ms;

  // Una sola fila activa; las restantes quedan en alta impedancia para
  // evitar cortocircuitos entre filas al pulsar varias teclas.
  for (const uint8_t row : kRowPins) pinMode(row, INPUT);
  digitalWrite(kRowPins[row_], LOW);
  pinMode(kRowPins[row_], OUTPUT);
  delayMicroseconds(5);
  for (uint8_t column = 0; column < kCols; ++column) {
    const bool pressed = digitalRead(kColumnPins[column]) == LOW;
    if (pressed != raw_[row_][column]) {
      raw_[row_][column] = pressed;
      changed_ms_[row_][column] = now_ms;
    } else if (stable_[row_][column] != pressed &&
               now_ms - changed_ms_[row_][column] >= config::hardware::kKeypadDebounceMs) {
      stable_[row_][column] = pressed;
      enqueue(pressed ? KeypadEventType::Pressed : KeypadEventType::Released,
              kKeys[row_][column]);
    }
  }
  pinMode(kRowPins[row_], INPUT);
  row_ = static_cast<uint8_t>((row_ + 1U) % kRows);
}

bool KeypadManager::popEvent(KeypadEvent& event) {
  if (head_ == tail_) return false;
  event = queue_[tail_];
  tail_ = static_cast<uint8_t>((tail_ + 1U) % kQueueSize);
  return true;
}

bool KeypadManager::isPressed(const char key) const {
  for (uint8_t row = 0; row < kRows; ++row) {
    for (uint8_t column = 0; column < kCols; ++column) {
      if (kKeys[row][column] == key) return stable_[row][column];
    }
  }
  return false;
}

void KeypadManager::enqueue(const KeypadEventType type, const char key) {
  const uint8_t next = static_cast<uint8_t>((head_ + 1U) % kQueueSize);
  if (next == tail_) return;  // Cola llena: conservar los eventos anteriores.
  queue_[head_] = KeypadEvent{type, key};
  head_ = next;
}

}  // namespace iop
