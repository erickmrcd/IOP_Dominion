#include <unity.h>
#include <Arduino.h>
#include <initializer_list>

#include "board/board_init.h"
#include "board/self_test.h"
#include "hal/buttons.h"
#include "hal/buzzer.h"
#include "hal/display_manager.h"
#include "hal/keypad_manager.h"
#include "hal/lora_manager.h"
#include "hal/outputs.h"
#include "hal/spi_bus.h"

using namespace iop;

void setUp() { fake_arduino::reset(); SPI = SPIClass{}; Serial.feed(""); }
void tearDown() { TEST_ASSERT_FALSE(fake_arduino::invalid_access); }

struct Bench {
  SelfTest test;
  Buttons buttons;
  KeypadManager keypad;
  Outputs outputs;
  Buzzer buzzer;
  DisplayManager display;
  SpiBus spi;
  LoRaManager lora;
  Bench() {
    buttons.begin();
    keypad.begin();
    outputs.begin();
    buzzer.begin();
    spi.begin();
    BoardBringupResult bringup{};
    bringup.spi_ready = true;
    test.begin(true, 0, bringup);
  }
  void update(uint32_t now) {
    fake_arduino::now_ms = now;
    test.update(now, buttons, keypad, outputs, buzzer, display, spi, lora);
  }
  void command(const char* text, uint32_t now) { Serial.feed(text); update(now); }
};

void assertOutputsOff() {
  for (const uint8_t pin : {16, 17, 25})
    TEST_ASSERT_EQUAL(LOW, fake_arduino::pins[pin].level);
}

void test_selftest_rejects_invalid_and_overlong_commands() {
  Bench bench;
  for (const char* command : {"7a\n", "7abc\n", "8xyz\n", "9 \n", "+7\n",
                              "-0\n", "13\n", "9999\n", "t\n"}) {
    bench.command(command, 1000);
    assertOutputsOff();
    TEST_ASSERT_TRUE(bench.test.active());
  }
  bench.command("7\r\n", 1000);  // Se recupera tras un comando rechazado.
  TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[16].level);
}

void test_selftest_individual_pulses_stop_after_150_ms() {
  Bench bench;
  const char* commands[] = {"7\n", "8\n", "9\n"};
  const uint8_t pins[] = {16, 17, 25};
  uint32_t now = 1000;
  for (unsigned i = 0; i < 3; ++i) {
    bench.command(commands[i], now);
    for (const uint8_t pin : pins)
      TEST_ASSERT_EQUAL(pin == pins[i] ? HIGH : LOW, fake_arduino::pins[pin].level);
    bench.update(now + 149);
    TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[pins[i]].level);
    bench.update(now + 150);
    assertOutputsOff();
    now += 200;
  }
}

void test_selftest_disabled_buzzer2_keeps_r2_keys_working() {
  Bench bench;
  bench.command("9\n", 1000);
  TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[25].level);
  bench.command("10\n", 1005);
  assertOutputsOff();
  TEST_ASSERT_FALSE(bench.buzzer.secondAvailable());
  TEST_ASSERT_EQUAL(INPUT, fake_arduino::pins[33].mode);
  TEST_ASSERT_EQUAL(LOW, fake_arduino::pins[33].level);
  for (unsigned col = 0; col < 3; ++col) {
    fake_arduino::keys[1][col] = true;
    for (unsigned tick = 1; tick <= 20; ++tick)
      bench.update(1005 + col * 200 + tick * 5);
    TEST_ASSERT_TRUE(bench.keypad.isPressed("456"[col]));
    TEST_ASSERT_FALSE(bench.keypad.isPressed("123"[col]));
    TEST_ASSERT_FALSE(bench.keypad.isPressed("789"[col]));
    TEST_ASSERT_FALSE(bench.keypad.isPressed("*0#"[col]));
    fake_arduino::keys[1][col] = false;
    for (unsigned tick = 21; tick <= 40; ++tick)
      bench.update(1005 + col * 200 + tick * 5);
    TEST_ASSERT_FALSE(bench.keypad.isPressed("456"[col]));
  }
  TEST_ASSERT_FALSE(fake_arduino::pins[2].configured);
  TEST_ASSERT_FALSE(fake_arduino::unsafe_keypad_drive);
}

void test_selftest_pulse_stops_when_deadline_wraps_to_zero() {
  Bench bench;
  bench.command("7\n", UINT32_MAX - 149U);
  TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[16].level);
  bench.update(UINT32_MAX);
  TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[16].level);
  bench.update(0);
  assertOutputsOff();
}

void test_selftest_exit_stops_pulse_and_ignores_following_commands() {
  Bench bench;
  bench.command("9\n", 1000);
  TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[25].level);
  bench.command("0\n7\n", 1010);
  TEST_ASSERT_FALSE(bench.test.active());
  TEST_ASSERT_TRUE(bench.test.completed());
  assertOutputsOff();
  bench.update(1011);
  assertOutputsOff();
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_selftest_rejects_invalid_and_overlong_commands);
  RUN_TEST(test_selftest_individual_pulses_stop_after_150_ms);
  RUN_TEST(test_selftest_disabled_buzzer2_keeps_r2_keys_working);
  RUN_TEST(test_selftest_pulse_stops_when_deadline_wraps_to_zero);
  RUN_TEST(test_selftest_exit_stops_pulse_and_ignores_following_commands);
  return UNITY_END();
}
