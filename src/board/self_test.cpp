#include "board/self_test.h"

#include "config/app_config.h"
#include "config/node_config.h"
#include "board/board_init.h"
#include "core/protocol.h"
#include "hal/buttons.h"
#include "hal/buzzer.h"
#include "hal/display_manager.h"
#include "hal/lora_manager.h"
#include "hal/outputs.h"
#include "hal/spi_bus.h"
#include "hal/status_led.h"

namespace iop {

void SelfTest::begin(const bool enabled, const uint32_t now_ms,
                     const BoardBringupResult& bringup) {
  enabled_ = enabled;
  completed_ = !enabled;
  step_ = enabled ? SelfTestStep::Display : SelfTestStep::Idle;
  step_since_ms_ = now_ms;
  blue_seen_ = false;
  red_seen_ = false;
  report_.display_ok = bringup.display_ready;
  report_.buttons_ok = false;
  report_.outputs_ok = false;
  report_.shared_spi_ok = bringup.spi_ready;
  report_.lora_ok = bringup.lora_ready;
}

bool SelfTest::active() const {
  return enabled_;
}

bool SelfTest::completed() const {
  return completed_;
}

SelfTestStep SelfTest::step() const {
  return step_;
}

const SelfTestReport& SelfTest::report() const {
  return report_;
}

void SelfTest::update(const uint32_t now_ms, Buttons& buttons, StatusLed& status_led,
                      Outputs& outputs, Buzzer& buzzer, DisplayManager& display, SpiBus& spi_bus,
                      LoRaManager& lora) {
  if (!enabled_ || completed_) {
    return;
  }

  buttons.update(now_ms);

  switch (step_) {
    case SelfTestStep::Display:
      display.showSelfTestStep("SELFTEST", report_.display_ok ? "DISPLAY OK" : "DISPLAY FAIL",
                               "NEXT BUTTONS");
      if ((now_ms - step_since_ms_) >= config::app::kSelfTestStepAdvanceMs) {
        advance(SelfTestStep::Buttons, now_ms);
      }
      break;

    case SelfTestStep::Buttons: {
      const ButtonSnapshot& snap = buttons.snapshot();
      blue_seen_ = blue_seen_ || snap.blue_edge_pressed || snap.blue_pressed;
      red_seen_ = red_seen_ || snap.red_edge_pressed || snap.red_pressed;
      report_.buttons_ok = blue_seen_ && red_seen_;

      display.showSelfTestStep("SELFTEST", blue_seen_ ? "BLUE OK" : "PRESS BLUE",
                               red_seen_ ? "RED OK" : "PRESS RED");

      if (report_.buttons_ok) {
        advance(SelfTestStep::Outputs, now_ms);
      }
      break;
    }

    case SelfTestStep::Outputs: {
      StatusLedFrame led_frame{};
      led_frame.blue_blink = true;
      led_frame.red_blink = true;
      status_led.apply(led_frame, now_ms);

      OutputFrame frame{};
      frame.blue_button_light_on = true;
      frame.red_button_light_on = true;
      frame.blue_area_light_blink = true;
      frame.red_area_light_blink = true;
      outputs.apply(frame, now_ms);
      buzzer.setMode(BuzzerMode::Pulse);
      report_.outputs_ok = true;
      display.showSelfTestStep("SELFTEST", "OUTPUTS ACTIVE", "LED + BUZZ");

      if ((now_ms - step_since_ms_) >= config::app::kSelfTestOutputExerciseMs) {
        advance(SelfTestStep::SharedSpi, now_ms);
      }
      break;
    }

    case SelfTestStep::SharedSpi:
      report_.shared_spi_ok = spi_bus.smokeTest();
      display.showSelfTestStep("SELFTEST", report_.shared_spi_ok ? "SPI BUS OK" : "SPI BUS FAIL",
                               "LCD + LORA");
      if ((now_ms - step_since_ms_) >= config::app::kSelfTestStepAdvanceMs) {
        advance(report_.shared_spi_ok ? SelfTestStep::LoRa : SelfTestStep::Failed, now_ms);
      }
      break;

    case SelfTestStep::LoRa:
      if (lora.available()) {
        LocalNodeStatus status{};
        status.node_id = config::node::current().node_id;
        status.role = config::node::current().role;
        status.state = ControlState::NEUTRAL_IDLE;
        status.logical_tick = 1;
        status.lora_ready = true;
        status.self_test_active = true;
        const StatePacket packet = makeStatePacket(status, MessageType::SELF_TEST_PING, 1, now_ms);
        report_.lora_ok = lora.sendPacket(packet);
      } else {
        report_.lora_ok = false;
      }
      display.showSelfTestStep("SELFTEST", report_.lora_ok ? "LORA TX OK" : "LORA FAIL",
                               "BENCH PHASE 2");
      if ((now_ms - step_since_ms_) >= config::app::kSelfTestStepAdvanceMs) {
        advance(report_.lora_ok ? SelfTestStep::Summary : SelfTestStep::Failed, now_ms);
      }
      break;

    case SelfTestStep::Summary: {
      buzzer.setMode(BuzzerMode::Off);
      outputs.apply(OutputFrame{}, now_ms);
      status_led.set(true, false);
      const bool pass = report_.display_ok && report_.buttons_ok && report_.outputs_ok &&
                        report_.shared_spi_ok && report_.lora_ok;
      display.showSelfTestStep("SELFTEST", pass ? "PASS" : "PARTIAL FAIL",
                               pass ? "READY TO BOOT" : "CHECK DOCS");

      if ((now_ms - step_since_ms_) >= config::app::kSelfTestStepAdvanceMs) {
        advance(pass ? SelfTestStep::Done : SelfTestStep::Failed, now_ms);
      }
      break;
    }

    case SelfTestStep::Done:
      status_led.set(false, false);
      outputs.apply(OutputFrame{}, now_ms);
      buzzer.setMode(BuzzerMode::Off);
      buzzer.update(now_ms);
      enabled_ = false;
      completed_ = true;
      break;

    case SelfTestStep::Failed:
      status_led.apply(StatusLedFrame{false, false, true, true}, now_ms);
      outputs.apply(OutputFrame{}, now_ms);
      buzzer.setMode(BuzzerMode::Pulse);
      display.showSelfTestStep("SELFTEST", "FAILED", "CHECK WIRING");
      buzzer.update(now_ms);
      enabled_ = false;
      completed_ = true;
      break;

    case SelfTestStep::Idle:
      break;
  }

  buzzer.update(now_ms);
}

void SelfTest::advance(const SelfTestStep next_step, const uint32_t now_ms) {
  step_ = next_step;
  step_since_ms_ = now_ms;
}

}  // namespace iop
