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
  for (const uint8_t pin : {16, 17, 25, 33})
    TEST_ASSERT_EQUAL(LOW, fake_arduino::pins[pin].level);
}

void test_selftest_rejects_invalid_and_overlong_commands() {
  Bench bench;
  for (const char* command : {"7a\n", "7abc\n", "8xyz\n", "9 \n", "+7\n",
                              "-0\n", "14\n", "9999\n", "t\n"}) {
    bench.command(command, 1000);
    assertOutputsOff();
    TEST_ASSERT_TRUE(bench.test.active());
  }
  bench.command("7\r\n", 1000);  // Se recupera tras un comando rechazado.
  TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[16].level);
}

void test_selftest_individual_pulses_stop_after_150_ms() {
  Bench bench;
  const char* commands[] = {"7\n", "8\n", "9\n", "10\n"};
  const uint8_t pins[] = {16, 17, 25, 33};
  uint32_t now = 1000;
  for (unsigned i = 0; i < 4; ++i) {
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

void test_selftest_ble_health_without_mobile() {
  Bench bench;
  BoardBringupResult bringup;
  bringup.ble_enabled = true; bringup.ble_ready = true;
  bringup.ble_advertising_verified = true; bringup.ble_name_correct = true;
  bringup.ble_gatt_created = true;
  bench.test.begin(true, 0, bringup);
  bench.command("13\n", 1000);
  TEST_ASSERT_TRUE(bench.test.report().ble_checked);
  TEST_ASSERT_TRUE(bench.test.report().ble_initialized);
  TEST_ASSERT_TRUE(bench.test.report().ble_advertising_verified);
  TEST_ASSERT_TRUE(bench.test.report().ble_name_correct);
  TEST_ASSERT_TRUE(bench.test.report().ble_gatt_created);
  assertOutputsOff();
  bringup.ble_name_correct = false;
  bench.test.begin(true, 0, bringup);
  TEST_ASSERT_FALSE(bench.test.report().ble_name_correct);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_selftest_rejects_invalid_and_overlong_commands);
  RUN_TEST(test_selftest_individual_pulses_stop_after_150_ms);
  RUN_TEST(test_selftest_pulse_stops_when_deadline_wraps_to_zero);
  RUN_TEST(test_selftest_exit_stops_pulse_and_ignores_following_commands);
  RUN_TEST(test_selftest_ble_health_without_mobile);
  return UNITY_END();
}
