#include <Arduino.h>
#include <initializer_list>
#include <unity.h>

#include "config/app_config.h"
#include "config/game_config.h"
#include "config/pinout_config.h"
#include "core/control_inputs.h"
#include "core/game_logic.h"
#include "core/local_mode_selector.h"
#include "core/match_config.h"
#include "hal/buttons.h"
#include "hal/keypad_manager.h"

using namespace iop;

void setUp() { fake_arduino::reset(); }
void tearDown() {
  TEST_ASSERT_FALSE(fake_arduino::invalid_access);
  TEST_ASSERT_FALSE(fake_arduino::unsafe_keypad_drive);
}

namespace {

// Escaneo de HAL a 5 ms y consumidor de juego a 20 ms, como en runtime.
struct RuntimeInputs {
  Buttons buttons;
  KeypadManager keypad;
  ControlInputs inputs;
  GameLogic game;
  uint32_t now_ms = 0;

  explicit RuntimeInputs(CaptureControls controls = CaptureControls::Exclusive) {
    buttons.begin();
    keypad.begin();
    inputs.begin(now_ms, buttons.snapshot());
    game.begin(now_ms, LocalGameParameters{}, Team::None, controls);
  }

  void advance(const uint32_t duration_ms) {
    for (uint32_t elapsed = 0; elapsed < duration_ms; elapsed += 5) {
      now_ms += 5;
      fake_arduino::now_ms = now_ms;
      buttons.update(now_ms);
      keypad.update(now_ms);
      KeypadEvent event{};
      while (keypad.popEvent(event)) {}
      inputs.update(buttons.snapshot(), keypad.isPressed(config::app::kBlueControlKey),
                    keypad.isPressed(config::app::kRedControlKey), now_ms);
      if (now_ms % config::game::kLogicTickMs == 0) {
        game.update(now_ms, inputs.snapshot());
        inputs.clearEdges();
      }
    }
  }
};

}  // namespace

void test_keypad_capture_cancel_neutralize_and_recapture() {
  RuntimeInputs runtime;
  fake_arduino::keys[0][0] = true;  // 1 no es un control de juego.
  runtime.advance(100);
  TEST_ASSERT_EQUAL(ControlState::NEUTRAL_IDLE, runtime.game.localStatus().state);
  fake_arduino::keys[0][0] = false;
  fake_arduino::keys[3][0] = true;  // * = azul.
  runtime.advance(100);
  TEST_ASSERT_EQUAL(ControlState::BLUE_CAPTURING, runtime.game.localStatus().state);
  fake_arduino::keys[3][0] = false;
  runtime.advance(100);
  TEST_ASSERT_EQUAL(ControlState::NEUTRAL_IDLE, runtime.game.localStatus().state);
  TEST_ASSERT_EQUAL(Team::None, runtime.game.localStatus().owner);

  fake_arduino::keys[3][2] = true;  // # = rojo.
  runtime.advance(100);
  TEST_ASSERT_EQUAL(ControlState::RED_CAPTURING, runtime.game.localStatus().state);
  runtime.advance(config::game::kDefaultCaptureHoldMs);
  TEST_ASSERT_EQUAL(Team::Red, runtime.game.localStatus().owner);
  runtime.advance(config::game::kCaptureCompleteSignalMs);
  TEST_ASSERT_EQUAL(ControlState::RED_OWNED, runtime.game.localStatus().state);
  fake_arduino::keys[3][2] = false;
  runtime.advance(100);

  fake_arduino::keys[3][0] = true;
  runtime.advance(100);
  TEST_ASSERT_EQUAL(ControlState::BLUE_NEUTRALIZING, runtime.game.localStatus().state);
  runtime.advance(config::game::kDefaultNeutralizeHoldMs);
  TEST_ASSERT_EQUAL(ControlState::NEUTRAL_IDLE, runtime.game.localStatus().state);
  TEST_ASSERT_EQUAL(Team::None, runtime.game.localStatus().owner);
  runtime.advance(100);
  TEST_ASSERT_EQUAL(ControlState::NEUTRAL_IDLE, runtime.game.localStatus().state);
  fake_arduino::keys[3][0] = false;
  runtime.advance(100);
  fake_arduino::keys[3][0] = true;
  runtime.advance(100 + config::game::kDefaultCaptureHoldMs);
  TEST_ASSERT_EQUAL(Team::Blue, runtime.game.localStatus().owner);
}

void test_same_team_button_and_key_handover_preserves_hold() {
  RuntimeInputs runtime;
  fake_arduino::pins[36].input = LOW;
  runtime.advance(500);
  TEST_ASSERT_EQUAL(ControlState::BLUE_CAPTURING, runtime.game.localStatus().state);
  fake_arduino::keys[3][0] = true;
  runtime.advance(100);
  fake_arduino::pins[36].input = HIGH;
  runtime.advance(100);
  TEST_ASSERT_EQUAL(ControlState::BLUE_CAPTURING, runtime.game.localStatus().state);
  TEST_ASSERT_GREATER_OR_EQUAL_UINT32(600, runtime.inputs.snapshot().blue_held_ms);
  fake_arduino::keys[3][0] = false;
  runtime.advance(100);
  TEST_ASSERT_EQUAL(ControlState::NEUTRAL_IDLE, runtime.game.localStatus().state);
}

void test_both_keys_cancel_capture_and_allow_selector_gesture() {
  RuntimeInputs runtime;
  fake_arduino::keys[3][0] = true;
  runtime.advance(100);
  TEST_ASSERT_EQUAL(ControlState::BLUE_CAPTURING, runtime.game.localStatus().state);
  fake_arduino::keys[3][2] = true;
  runtime.advance(100);
  TEST_ASSERT_EQUAL(ControlState::NEUTRAL_IDLE, runtime.game.localStatus().state);
  runtime.advance(config::app::kModeSelectorHoldOpenMs);
  TEST_ASSERT_TRUE(runtime.inputs.snapshot().blue_pressed);
  TEST_ASSERT_TRUE(runtime.inputs.snapshot().red_pressed);
  TEST_ASSERT_GREATER_OR_EQUAL_UINT32(config::app::kModeSelectorHoldOpenMs,
                                    runtime.inputs.snapshot().red_held_ms);
  TEST_ASSERT_EQUAL(Team::None, runtime.game.localStatus().owner);
  MatchConfig config{};
  buildDefaultMatchConfig(config, 1, NodeRole::Point);
  LocalModeSelector selector;
  selector.begin(true);
  selector.open(config, runtime.now_ms);
  TEST_ASSERT_TRUE(selector.active());
}

void test_short_key_tap_is_retained_until_selector_consumes_it() {
  ControlInputs inputs;
  ButtonSnapshot physical{};
  inputs.begin(0, physical);
  inputs.update(physical, true, false, 10);
  inputs.update(physical, false, false, 20);
  TEST_ASSERT_TRUE(inputs.snapshot().blue_edge_pressed);
  TEST_ASSERT_TRUE(inputs.snapshot().blue_edge_released);
  TEST_ASSERT_FALSE(inputs.snapshot().blue_pressed);
  MatchConfig config{};
  buildDefaultMatchConfig(config, 1, NodeRole::Point);
  LocalModeSelector selector;
  selector.begin(true);
  selector.open(config, 0);
  selector.update(80, inputs.snapshot());
  inputs.clearEdges();
  TEST_ASSERT_EQUAL(GameModeType::CONQUEST_SUPERIORITY, selector.workingConfig().game_mode);
  TEST_ASSERT_FALSE(selector.update(160, inputs.snapshot()));
}

void test_button_active_at_boot_does_not_block_keypad() {
  fake_arduino::pins[39].input = LOW;
  RuntimeInputs runtime;
  fake_arduino::keys[3][0] = true;
  runtime.advance(100);
  TEST_ASSERT_TRUE(runtime.buttons.snapshot().red_pressed);
  TEST_ASSERT_FALSE(runtime.inputs.snapshot().red_pressed);
  TEST_ASSERT_EQUAL(ControlState::BLUE_CAPTURING, runtime.game.localStatus().state);
  fake_arduino::pins[39].input = HIGH;
  runtime.advance(100);
  fake_arduino::pins[39].input = LOW;
  runtime.advance(100);
  TEST_ASSERT_TRUE(runtime.inputs.snapshot().red_pressed);
  TEST_ASSERT_EQUAL(ControlState::NEUTRAL_IDLE, runtime.game.localStatus().state);
}

void test_combined_hold_survives_clock_rollover() {
  ControlInputs inputs;
  ButtonSnapshot physical{};
  inputs.begin(UINT32_MAX - 20U, physical);
  inputs.update(physical, true, false, UINT32_MAX - 10U);
  inputs.clearEdges();
  inputs.update(physical, true, false, 5);
  TEST_ASSERT_EQUAL_UINT32(16, inputs.snapshot().blue_held_ms);
  TEST_ASSERT_FALSE(inputs.snapshot().blue_edge_pressed);
  inputs.update(physical, false, false, 10);
  TEST_ASSERT_TRUE(inputs.snapshot().blue_edge_released);
  TEST_ASSERT_EQUAL_UINT32(0, inputs.snapshot().blue_held_ms);
}

void test_conquest_challenger_survives_capture_signal_and_defender_hold() {
  using namespace config::pinout;
  for (const bool red_captures : {true, false}) {
    fake_arduino::reset();
    RuntimeInputs runtime(CaptureControls::AllowChallenge);
    const uint8_t defender = red_captures ? PIN_BUTTON_2 : PIN_BUTTON_1;
    const uint8_t challenger = red_captures ? PIN_BUTTON_1 : PIN_BUTTON_2;
    const auto owned = red_captures ? ControlState::RED_OWNED : ControlState::BLUE_OWNED;
    const auto neutralizing = red_captures ? ControlState::BLUE_NEUTRALIZING :
                                            ControlState::RED_NEUTRALIZING;
    const auto capturing = red_captures ? ControlState::BLUE_CAPTURING : ControlState::RED_CAPTURING;

    fake_arduino::pins[defender].input = LOW;
    runtime.advance(config::game::kDefaultCaptureHoldMs + 100);
    TEST_ASSERT_EQUAL(ControlState::SIGNALING_CAPTURE_COMPLETE, runtime.game.localStatus().state);
    fake_arduino::pins[challenger].input = LOW;
    runtime.advance(100);
    TEST_ASSERT_EQUAL(ControlState::SIGNALING_CAPTURE_COMPLETE, runtime.game.localStatus().state);
    runtime.advance(config::game::kCaptureCompleteSignalMs);
    TEST_ASSERT_EQUAL(neutralizing, runtime.game.localStatus().state);
    const uint32_t began = runtime.game.localStatus().state_since_ms;
    const uint32_t elapsed = runtime.now_ms - began;
    runtime.advance(config::game::kDefaultNeutralizeHoldMs - elapsed - 20);
    TEST_ASSERT_EQUAL(neutralizing, runtime.game.localStatus().state);
    runtime.advance(20);
    TEST_ASSERT_EQUAL(ControlState::NEUTRAL_IDLE, runtime.game.localStatus().state);

    fake_arduino::pins[defender].input = HIGH;
    runtime.advance(100);
    TEST_ASSERT_EQUAL(ControlState::NEUTRAL_IDLE, runtime.game.localStatus().state);
    fake_arduino::pins[challenger].input = HIGH;
    runtime.advance(100);
    fake_arduino::pins[challenger].input = LOW;
    runtime.advance(100);
    TEST_ASSERT_EQUAL(capturing, runtime.game.localStatus().state);
    runtime.advance(config::game::kDefaultCaptureHoldMs + config::game::kCaptureCompleteSignalMs);
    TEST_ASSERT_NOT_EQUAL(owned, runtime.game.localStatus().state);
    TEST_ASSERT_EQUAL(red_captures ? Team::Blue : Team::Red, runtime.game.localStatus().owner);
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_keypad_capture_cancel_neutralize_and_recapture);
  RUN_TEST(test_same_team_button_and_key_handover_preserves_hold);
  RUN_TEST(test_both_keys_cancel_capture_and_allow_selector_gesture);
  RUN_TEST(test_short_key_tap_is_retained_until_selector_consumes_it);
  RUN_TEST(test_button_active_at_boot_does_not_block_keypad);
  RUN_TEST(test_combined_hold_survives_clock_rollover);
  RUN_TEST(test_conquest_challenger_survives_capture_signal_and_defender_hold);
  return UNITY_END();
}
