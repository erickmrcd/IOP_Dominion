#include <unity.h>
#include <Arduino.h>
#include <initializer_list>

#include "config/game_config.h"
#include "config/hardware_config.h"
#include "config/node_config.h"
#include "config/pinout_config.h"
#include "hal/buttons.h"
#include "hal/buzzer.h"
#include "hal/keypad_manager.h"
#include "hal/outputs.h"
#include "hal/spi_bus.h"

using namespace iop;

void setUp() { fake_arduino::reset(); SPI = SPIClass{}; }
void tearDown() { TEST_ASSERT_FALSE(fake_arduino::invalid_access); }

void test_fixed_physical_pinout() {
  using namespace config::pinout;
  const uint8_t actual[] = {
      PIN_LCD_CS, PIN_LCD_DC, PIN_LCD_RST, PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI,
      PIN_LORA_RST, PIN_LORA_CS, PIN_LORA_DIO0, PIN_BUTTON_1, PIN_BUTTON_2,
      PIN_LIGHT_GROUP_1, PIN_LIGHT_GROUP_2, PIN_BUZZER_1, PIN_BUZZER_2,
      PIN_KEYPAD_C1, PIN_KEYPAD_C2, PIN_KEYPAD_C3,
      PIN_KEYPAD_R1, PIN_KEYPAD_R2, PIN_KEYPAD_R3, PIN_KEYPAD_R4};
  const uint8_t physical[] = {15, 4, 5, 18, 19, 23, 14, 27, 26, 36, 39,
                             16, 17, 25, 255, 34, 35, 32, 13, 33, 21, 22};
  TEST_ASSERT_EQUAL_UINT8_ARRAY(physical, actual, sizeof(physical));
  TEST_ASSERT_EQUAL_UINT32(433000000UL, config::node::current().lora_frequency_hz);
}

void test_buttons_boot_state_debounce_and_release() {
  Buttons buttons;
  fake_arduino::pins[39].input = LOW;
  buttons.begin();
  TEST_ASSERT_EQUAL(INPUT, fake_arduino::pins[36].mode);
  TEST_ASSERT_EQUAL(INPUT, fake_arduino::pins[39].mode);
  TEST_ASSERT_TRUE(buttons.snapshot().red_pressed);
  TEST_ASSERT_FALSE(buttons.snapshot().blue_pressed);
  fake_arduino::pins[36].input = LOW;
  buttons.update(10);
  buttons.update(10 + config::game::kButtonDebounceMs - 1);
  TEST_ASSERT_FALSE(buttons.snapshot().blue_pressed);
  buttons.update(10 + config::game::kButtonDebounceMs);
  TEST_ASSERT_TRUE(buttons.snapshot().blue_edge_pressed);
  TEST_ASSERT_TRUE(buttons.bothPressed());
  buttons.update(100);
  TEST_ASSERT_FALSE(buttons.snapshot().blue_edge_pressed);
  fake_arduino::pins[36].input = HIGH;
  buttons.update(110);
  buttons.update(110 + config::game::kButtonDebounceMs);
  TEST_ASSERT_TRUE(buttons.snapshot().blue_edge_released);
  TEST_ASSERT_EQUAL_UINT32(0, buttons.snapshot().blue_held_ms);
}

void test_light_groups_and_enabled_buzzer_leave_r2_untouched() {
  Outputs outputs;
  Buzzer buzzer;
  outputs.begin();
  buzzer.begin();
  TEST_ASSERT_FALSE(buzzer.secondAvailable());
  for (const uint8_t pin : {16, 17, 25}) {
    TEST_ASSERT_EQUAL(OUTPUT, fake_arduino::pins[pin].mode);
    TEST_ASSERT_EQUAL(LOW, fake_arduino::pins[pin].level);
  }
  OutputFrame frame{};
  frame.blue_area_light_blink = true;
  frame.red_area_light_on = true;
  outputs.apply(frame, 0);
  TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[16].level);
  TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[17].level);
  outputs.apply(frame, config::game::kAuxOutputBlinkIntervalMs);
  TEST_ASSERT_EQUAL(LOW, fake_arduino::pins[16].level);
  TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[17].level);
  outputs.setIndividual(true, false);
  TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[16].level);
  TEST_ASSERT_EQUAL(LOW, fake_arduino::pins[17].level);
  buzzer.setIndividual(false, true);
  TEST_ASSERT_EQUAL(LOW, fake_arduino::pins[25].level);
  TEST_ASSERT_EQUAL(LOW, fake_arduino::pins[33].level);
  buzzer.setMode(BuzzerMode::Pulse);
  buzzer.update(0);
  TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[25].level);
  TEST_ASSERT_EQUAL(LOW, fake_arduino::pins[33].level);
  buzzer.update(config::game::kBuzzerPulseIntervalMs);
  TEST_ASSERT_EQUAL(LOW, fake_arduino::pins[25].level);
  TEST_ASSERT_EQUAL(LOW, fake_arduino::pins[33].level);
  buzzer.setMode(BuzzerMode::Constant);
  buzzer.update(1000);
  TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[25].level);
  TEST_ASSERT_EQUAL(LOW, fake_arduino::pins[33].level);
  buzzer.setMode(BuzzerMode::Off);
  buzzer.update(1001);
  TEST_ASSERT_EQUAL(LOW, fake_arduino::pins[25].level);
  TEST_ASSERT_EQUAL(LOW, fake_arduino::pins[33].level);
  TEST_ASSERT_FALSE(fake_arduino::pins[12].configured);
  TEST_ASSERT_FALSE(fake_arduino::pins[33].configured);
  TEST_ASSERT_FALSE(fake_arduino::pins[2].configured);
  TEST_ASSERT_FALSE(fake_arduino::unsafe_keypad_drive);
  TEST_ASSERT_FALSE(fake_arduino::pins[1].configured);
  TEST_ASSERT_FALSE(fake_arduino::pins[3].configured);
}

void test_driver_polarity_levels() {
  using namespace config::hardware;
  TEST_ASSERT_EQUAL(LOW, outputLevel(false, Polarity::ActiveHigh));
  TEST_ASSERT_EQUAL(HIGH, outputLevel(true, Polarity::ActiveHigh));
  TEST_ASSERT_EQUAL(HIGH, outputLevel(false, Polarity::ActiveLow));
  TEST_ASSERT_EQUAL(LOW, outputLevel(true, Polarity::ActiveLow));
}

void scan(KeypadManager& keypad, uint32_t& now, unsigned ticks) {
  for (unsigned i = 0; i < ticks; ++i) {
    now += 5;
    keypad.update(now);
  }
}

void test_keypad_all_keys_press_release_and_high_impedance() {
  KeypadManager keypad;
  keypad.begin();
  for (const uint8_t pin : {13, 33, 21, 22, 34, 35})
    TEST_ASSERT_EQUAL(INPUT, fake_arduino::pins[pin].mode);
  TEST_ASSERT_EQUAL(INPUT_PULLUP, fake_arduino::pins[32].mode);
  const char keys[4][3] = {{'1', '2', '3'}, {'4', '5', '6'},
                         {'7', '8', '9'}, {'*', '0', '#'}};
  uint32_t now = 0;
  for (unsigned row = 0; row < 4; ++row) {
    for (unsigned col = 0; col < 3; ++col) {
      fake_arduino::keys[row][col] = true;
      scan(keypad, now, 12);
      KeypadEvent event{};
      TEST_ASSERT_TRUE(keypad.popEvent(event));
      TEST_ASSERT_EQUAL(keys[row][col], event.key);
      TEST_ASSERT_EQUAL(static_cast<int>(KeypadEventType::Pressed), static_cast<int>(event.type));
      TEST_ASSERT_FALSE(keypad.popEvent(event));
      fake_arduino::keys[row][col] = false;
      scan(keypad, now, 12);
      TEST_ASSERT_TRUE(keypad.popEvent(event));
      TEST_ASSERT_EQUAL(keys[row][col], event.key);
      TEST_ASSERT_EQUAL(static_cast<int>(KeypadEventType::Released), static_cast<int>(event.type));
      TEST_ASSERT_FALSE(keypad.popEvent(event));
    }
  }
  TEST_ASSERT_FALSE(fake_arduino::unsafe_keypad_drive);
}

void test_keypad_bounce_rollover_and_reinitialization() {
  KeypadManager keypad;
  keypad.begin();
  uint32_t now = UINT32_MAX - 20U;
  fake_arduino::keys[0][0] = true;
  scan(keypad, now, 3);
  fake_arduino::keys[0][0] = false;
  scan(keypad, now, 3);
  KeypadEvent event{};
  TEST_ASSERT_FALSE(keypad.popEvent(event));
  fake_arduino::keys[0][0] = true;
  scan(keypad, now, 12);
  TEST_ASSERT_TRUE(keypad.popEvent(event));
  TEST_ASSERT_EQUAL('1', event.key);
  fake_arduino::keys[0][0] = false;
  scan(keypad, now, 12);
  keypad.begin();  // Descarta eventos y estado previos.
  TEST_ASSERT_FALSE(keypad.popEvent(event));
  scan(keypad, now, 12);
  TEST_ASSERT_FALSE(keypad.popEvent(event));
  TEST_ASSERT_FALSE(fake_arduino::unsafe_keypad_drive);
}

void test_buttons_and_keypad_do_not_share_inputs() {
  Buttons buttons;
  KeypadManager keypad;
  buttons.begin();
  keypad.begin();
  uint32_t now = 0;
  fake_arduino::pins[36].input = LOW;
  fake_arduino::pins[39].input = LOW;
  for (unsigned tick = 0; tick < 20; ++tick) {
    now += 5;
    buttons.update(now);
    keypad.update(now);
  }
  TEST_ASSERT_TRUE(buttons.bothPressed());
  KeypadEvent event{};
  TEST_ASSERT_FALSE(keypad.popEvent(event));
  fake_arduino::pins[36].input = HIGH;
  fake_arduino::pins[39].input = HIGH;
  fake_arduino::keys[3][0] = true;
  fake_arduino::keys[3][2] = true;
  for (unsigned tick = 0; tick < 20; ++tick) {
    now += 5;
    buttons.update(now);
    keypad.update(now);
  }
  TEST_ASSERT_FALSE(buttons.snapshot().blue_pressed);
  TEST_ASSERT_FALSE(buttons.snapshot().red_pressed);
  TEST_ASSERT_TRUE(keypad.isPressed('*'));
  TEST_ASSERT_TRUE(keypad.isPressed('#'));
  TEST_ASSERT_FALSE(keypad.isPressed('0'));
  TEST_ASSERT_FALSE(fake_arduino::unsafe_keypad_drive);
}

void test_single_spi_bus_and_independent_chip_selects() {
  SpiBus bus;
  TEST_ASSERT_FALSE(bus.available());
  TEST_ASSERT_FALSE(bus.smokeTest());
  bus.begin();
  bus.begin();
  TEST_ASSERT_EQUAL(1, SPI.begin_count);
  TEST_ASSERT_EQUAL(18, SPI.sck_pin);
  TEST_ASSERT_EQUAL(19, SPI.miso_pin);
  TEST_ASSERT_EQUAL(23, SPI.mosi_pin);
  TEST_ASSERT_TRUE(&bus.raw() == &SPI);
  for (const auto device : {SpiDevice::Display, SpiDevice::LoRa}) {
    bus.prepare(device);
    TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[15].level);
    TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[27].level);
    TEST_ASSERT_EQUAL(static_cast<int>(device), static_cast<int>(bus.activeDevice()));
    // El driver baja su CS; release debe dejar ambos deseleccionados.
    digitalWrite(device == SpiDevice::Display ? 15 : 27, LOW);
    bus.release();
    TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[15].level);
    TEST_ASSERT_EQUAL(HIGH, fake_arduino::pins[27].level);
    TEST_ASSERT_EQUAL(static_cast<int>(SpiDevice::None), static_cast<int>(bus.activeDevice()));
  }
  TEST_ASSERT_TRUE(bus.smokeTest());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_fixed_physical_pinout);
  RUN_TEST(test_buttons_boot_state_debounce_and_release);
  RUN_TEST(test_light_groups_and_enabled_buzzer_leave_r2_untouched);
  RUN_TEST(test_driver_polarity_levels);
  RUN_TEST(test_keypad_all_keys_press_release_and_high_impedance);
  RUN_TEST(test_keypad_bounce_rollover_and_reinitialization);
  RUN_TEST(test_buttons_and_keypad_do_not_share_inputs);
  RUN_TEST(test_single_spi_bus_and_independent_chip_selects);
  return UNITY_END();
}
