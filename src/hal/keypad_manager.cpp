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
constexpr uint32_t kColumnScanIntervalMs = 5;

}  // namespace

void KeypadManager::begin() {
  head_ = tail_ = column_ = 0;
  last_scan_ms_ = 0;
  for (uint8_t row = 0; row < kRows; ++row) {
    for (uint8_t column = 0; column < kCols; ++column) {
      raw_[row][column] = stable_[row][column] = false;
      changed_ms_[row][column] = 0;
    }
  }
  // GPIO34/35/36/39 carecen de pull-up interno: cada fila necesita
  // resistencia pull-up externa a 3.3V. INPUT_PULLUP no funcionaria.
  for (const uint8_t row : kRowPins) pinMode(row, INPUT);
  for (const uint8_t column : kColumnPins) {
    pinMode(column, INPUT);
    digitalWrite(column, LOW);  // Sin pull-up; precargar el nivel de escaneo.
  }
}

void KeypadManager::update(const uint32_t now_ms) {
  if (last_scan_ms_ != 0 && now_ms - last_scan_ms_ < kColumnScanIntervalMs) return;
  last_scan_ms_ = now_ms;

  // Una sola columna activa; las restantes quedan en alta impedancia para
  // evitar cortocircuitos entre columnas al pulsar varias teclas.
  for (const uint8_t column : kColumnPins) pinMode(column, INPUT);
  digitalWrite(kColumnPins[column_], LOW);
  pinMode(kColumnPins[column_], OUTPUT);
  delayMicroseconds(5);
  for (uint8_t row = 0; row < kRows; ++row) {
    const bool pressed = digitalRead(kRowPins[row]) == LOW;
    if (pressed != raw_[row][column_]) {
      raw_[row][column_] = pressed;
      changed_ms_[row][column_] = now_ms;
    } else if (stable_[row][column_] != pressed &&
               now_ms - changed_ms_[row][column_] >= config::hardware::kKeypadDebounceMs) {
      stable_[row][column_] = pressed;
      enqueue(pressed ? KeypadEventType::Pressed : KeypadEventType::Released,
              kKeys[row][column_]);
    }
  }
  pinMode(kColumnPins[column_], INPUT);
  column_ = static_cast<uint8_t>((column_ + 1U) % kCols);
}

bool KeypadManager::popEvent(KeypadEvent& event) {
  if (head_ == tail_) return false;
  event = queue_[tail_];
  tail_ = static_cast<uint8_t>((tail_ + 1U) % kQueueSize);
  return true;
}

void KeypadManager::enqueue(const KeypadEventType type, const char key) {
  const uint8_t next = static_cast<uint8_t>((head_ + 1U) % kQueueSize);
  if (next == tail_) return;  // Cola llena: conservar los eventos anteriores.
  queue_[head_] = KeypadEvent{type, key};
  head_ = next;
}

}  // namespace iop
