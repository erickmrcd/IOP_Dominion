#pragma once

#include <stdint.h>

// Simulacion exclusiva de native_test; nunca entra en builds ESP32.
constexpr uint8_t LOW = 0;
constexpr uint8_t HIGH = 1;
constexpr uint8_t INPUT = 1;
constexpr uint8_t OUTPUT = 3;
constexpr uint8_t INPUT_PULLUP = 5;
constexpr uint8_t INPUT_PULLDOWN = 9;

namespace fake_arduino {
struct Pin {
  uint8_t mode = INPUT;
  uint8_t level = LOW;
  uint8_t input = HIGH;
  bool configured = false;
};
inline Pin pins[40]{};
inline bool keys[4][3]{};
inline uint32_t now_ms = 0;
inline bool invalid_access = false;
inline bool unsafe_keypad_drive = false;
// Matriz del esquema fisico, independiente de las constantes del firmware.
inline uint8_t row_pins[] = {13, 33, 21, 22};
inline uint8_t column_pins[] = {34, 35, 32};

inline void checkKeypad() {
  unsigned driven = 0;
  for (const uint8_t pin : row_pins) {
    if (pins[pin].mode == OUTPUT) {
      ++driven;
      if (pins[pin].level != LOW) unsafe_keypad_drive = true;
    }
  }
  for (const uint8_t pin : column_pins) {
    if (pins[pin].mode == OUTPUT) unsafe_keypad_drive = true;
  }
  if (driven > 1) unsafe_keypad_drive = true;
}
inline void reset() {
  for (auto& pin : pins) pin = Pin{};
  for (auto& row : keys) for (auto& key : row) key = false;
  now_ms = 0;
  invalid_access = unsafe_keypad_drive = false;
}
}  // namespace fake_arduino

inline void pinMode(const uint8_t pin, const uint8_t mode) {
  using namespace fake_arduino;
  if (pin >= 40 || (pin >= 34 && mode != INPUT)) {
    invalid_access = true;
    return;
  }
  pins[pin].mode = mode;
  pins[pin].configured = true;
  checkKeypad();
}
inline void digitalWrite(const uint8_t pin, const uint8_t level) {
  using namespace fake_arduino;
  if (pin >= 34) { invalid_access = true; return; }
  pins[pin].level = level;
  checkKeypad();
}
inline int digitalRead(const uint8_t pin) {
  using namespace fake_arduino;
  if (pin >= 40) { invalid_access = true; return HIGH; }
  for (unsigned col = 0; col < 3; ++col) {
    if (column_pins[col] != pin) continue;
    for (unsigned row = 0; row < 4; ++row) {
      const auto& driven_row = pins[row_pins[row]];
      if (keys[row][col] && driven_row.mode == OUTPUT && driven_row.level == LOW) return LOW;
    }
    return HIGH;  // Pull-up externo C1/C2, interno C3.
  }
  return pins[pin].input;
}
inline uint32_t millis() { return fake_arduino::now_ms; }
inline void delayMicroseconds(uint32_t) {}

class FakeSerial {
 public:
  void feed(const char* text) { input_ = text; }
  int available() const { return input_ != nullptr && *input_ != '\0'; }
  int read() { return available() ? *input_++ : -1; }
  template <typename T> void print(T) {}
  template <typename T> void println(T) {}
 private:
  const char* input_ = nullptr;
};
inline FakeSerial Serial;
