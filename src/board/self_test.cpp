#include "board/self_test.h"

#include <Arduino.h>
#include <stdlib.h>

#include "board/board_init.h"
#include "config/feature_flags.h"
#include "config/node_config.h"
#include "core/protocol.h"
#include "hal/buttons.h"
#include "hal/buzzer.h"
#include "hal/display_manager.h"
#include "hal/keypad_manager.h"
#include "hal/lora_manager.h"
#include "hal/outputs.h"
#include "hal/spi_bus.h"

namespace iop {
namespace {

constexpr uint32_t kTestPulseMs = 150;

void logResult(const char* component, const bool ok) {
  Serial.print("[SELFTEST] ");
  Serial.print(component);
  Serial.print(" ........ ");
  Serial.println(ok ? "OK" : "FAIL");
}

}  // namespace

void SelfTest::begin(const bool enabled, const uint32_t now_ms,
                     const BoardBringupResult& bringup) {
  (void)now_ms;
  enabled_ = enabled;
  completed_ = !enabled;
  menu_shown_ = false;
  selected_ = 0;
  pulse_until_ms_ = 0;
  pulse_active_ = false;
  command_length_ = 0;
  command_invalid_ = false;
  report_ = SelfTestReport{};
  report_.spi_ok = bringup.spi_ready;
  report_.display_initialized = bringup.display_ready;
  report_.lora_ok = bringup.lora_ready;
  report_.ble_checked = bringup.ble_enabled;
  report_.ble_initialized = bringup.ble_ready;
  report_.ble_advertising_verified = bringup.ble_advertising_verified;
  report_.ble_name_correct = bringup.ble_name_correct;
  report_.ble_gatt_created = bringup.ble_gatt_created;
}

bool SelfTest::active() const { return enabled_; }
bool SelfTest::completed() const { return completed_; }
const SelfTestReport& SelfTest::report() const { return report_; }

void SelfTest::select(const uint8_t test, const uint32_t now_ms,
                      DisplayManager& display, Outputs& outputs, Buzzer& buzzer) {
  selected_ = test;
  outputs.setIndividual(false, false);
  buzzer.setIndividual(false, false);
  pulse_until_ms_ = 0;
  pulse_active_ = false;
  switch (test) {
    case 0:
      display.showSelfTestStep("SELFTEST", "EXIT", "NORMAL MODE");
      enabled_ = false;
      completed_ = true;
      Serial.println("[SELFTEST] Exit; normal runtime starts");
      break;
    case 1: display.showSelfTestStep("SELFTEST", "ESP32 BOOT", "OK"); break;
    case 2: display.showSelfTestStep("SELFTEST", "SPI BUS", report_.spi_ok ? "OK" : "FAIL"); break;
    case 3: display.showSelfTestStep("SELFTEST", "LCD INIT", report_.display_initialized ? "OK" : "FAIL"); break;
    case 4: display.showSelfTestStep("BUTTON 1", "PRESS / RELEASE", "SEE SERIAL"); break;
    case 5: display.showSelfTestStep("BUTTON 2", "PRESS / RELEASE", "SEE SERIAL"); break;
    case 6: display.showSelfTestStep("KEYPAD", "PRESS A KEY", "SEE SERIAL"); break;
    case 7:
      display.showSelfTestStep("LIGHT GROUP 1", "150 MS PULSE", "SEE HARDWARE");
      outputs.setIndividual(true, false);
      pulse_until_ms_ = now_ms + kTestPulseMs;
      pulse_active_ = true;
      Serial.println("[SELFTEST] LIGHT1 ..... PULSE; verify visually");
      break;
    case 8:
      display.showSelfTestStep("LIGHT GROUP 2", "150 MS PULSE", "SEE HARDWARE");
      outputs.setIndividual(false, true);
      pulse_until_ms_ = now_ms + kTestPulseMs;
      pulse_active_ = true;
      Serial.println("[SELFTEST] LIGHT2 ..... PULSE; verify visually");
      break;
    case 9:
      display.showSelfTestStep("BUZZER 1", "150 MS PULSE", "SEE HARDWARE");
      buzzer.setIndividual(true, false);
      pulse_until_ms_ = now_ms + kTestPulseMs;
      pulse_active_ = true;
      Serial.println("[SELFTEST] BUZZER1 .... PULSE; verify audibly");
      break;
    case 10:
      display.showSelfTestStep("BUZZER 2", "150 MS PULSE", "SEE HARDWARE");
      buzzer.setIndividual(false, true);
      pulse_until_ms_ = now_ms + kTestPulseMs;
      pulse_active_ = true;
      Serial.println("[SELFTEST] BUZZER2 .... PULSE; verify audibly");
      break;
    case 11: display.showSelfTestStep("LORA INIT", report_.lora_ok ? "OK" : "FAIL", "NO TX"); break;
    case 12:
      display.showSelfTestStep("LORA RX", report_.lora_ok ? "WAITING" : "FAIL", "TX: t + ANTENNA");
      Serial.println("[SELFTEST] LoRa RX active. TX requires antenna and IOP_SELF_TEST_ALLOW_RF_TX=1.");
      break;
    case 13:
      display.showSelfTestStep("BLE INIT", !report_.ble_checked ? "DISABLED" :
        (report_.ble_initialized && report_.ble_advertising_verified && report_.ble_name_correct &&
         report_.ble_gatt_created ? "OK" : "FAIL"), "NO PHONE REQUIRED");
      break;
    default: break;
  }
}

void SelfTest::update(const uint32_t now_ms, Buttons& buttons, KeypadManager& keypad,
                      Outputs& outputs, Buzzer& buzzer, DisplayManager& display,
                      SpiBus& spi_bus, LoRaManager& lora) {
  if (!enabled_ || completed_) return;
  if (!menu_shown_) {
    menu_shown_ = true;
    display.showSelfTestStep("IOP DOMINION", "SELFTEST READY", "SERIAL 1..13");
    Serial.println("[SELFTEST] [1] ESP32 boot ........ OK");
    logResult("[2] SPI bus", report_.spi_ok);
    logResult("[3] LCD init", report_.display_initialized);
    Serial.println("[SELFTEST] [4] BUTTON_1 .... WAITING");
    Serial.println("[SELFTEST] [5] BUTTON_2 .... WAITING");
    Serial.println("[SELFTEST] [6] KEYPAD ...... WAITING");
    Serial.println("[SELFTEST] [7] LIGHT_GROUP_1: command 7");
    Serial.println("[SELFTEST] [8] LIGHT_GROUP_2: command 8");
    Serial.println("[SELFTEST] [9] BUZZER_1: command 9");
    Serial.println("[SELFTEST] [10] BUZZER_2: command 10");
    logResult("[11] LoRa init", report_.lora_ok);
    if (report_.ble_checked) {
      logResult("[13] BLE stack", report_.ble_initialized);
      logResult("BLE advertising", report_.ble_advertising_verified);
      logResult("BLE node name", report_.ble_name_correct);
      logResult("BLE GATT", report_.ble_gatt_created);
    } else Serial.println("[SELFTEST] [13] BLE ...... DISABLED");
    Serial.println("[SELFTEST] [12] LoRa RX: command 12; TX: command t after antenna check");
    Serial.println("[SELFTEST] Enter 1..13, 0 to exit. Outputs pulse for 150 ms.");
    logResult("SPI local", spi_bus.smokeTest());
  }

  buttons.update(now_ms);
  const auto& state = buttons.snapshot();
  if (state.blue_edge_pressed || state.blue_edge_released) {
    report_.button1_seen = true;
    Serial.println(state.blue_pressed ? "[SELFTEST] BUTTON1 .... PRESSED" :
                                        "[SELFTEST] BUTTON1 .... RELEASED");
    if (selected_ == 4) display.showSelfTestStep("BUTTON 1", state.blue_pressed ? "PRESSED" : "RELEASED", "SEE SERIAL");
  }
  if (state.red_edge_pressed || state.red_edge_released) {
    report_.button2_seen = true;
    Serial.println(state.red_pressed ? "[SELFTEST] BUTTON2 .... PRESSED" :
                                       "[SELFTEST] BUTTON2 .... RELEASED");
    if (selected_ == 5) display.showSelfTestStep("BUTTON 2", state.red_pressed ? "PRESSED" : "RELEASED", "SEE SERIAL");
  }

  keypad.update(now_ms);
  KeypadEvent event{};
  while (keypad.popEvent(event)) {
    report_.keypad_seen = true;
    Serial.print("[SELFTEST] KEYPAD ..... KEY=");
    Serial.print(event.key);
    Serial.println(event.type == KeypadEventType::Pressed ? " PRESSED" : " RELEASED");
    if (selected_ == 6) {
      char line[] = "KEY=?";
      line[4] = event.key;
      display.showSelfTestStep("KEYPAD", line,
                               event.type == KeypadEventType::Pressed ? "PRESSED" : "RELEASED");
    }
  }

  // El deadline puede valer cero cuando millis() desborda.
  if (pulse_active_ && static_cast<int32_t>(now_ms - pulse_until_ms_) >= 0) {
    outputs.setIndividual(false, false);
    buzzer.setIndividual(false, false);
    pulse_until_ms_ = 0;
    pulse_active_ = false;
  }

  if (selected_ == 12 && lora.available()) {
    StatePacket packet{};
    if (lora.pollReceive(packet)) {
      Serial.print("[SELFTEST] LORA RX .... NODE=");
      Serial.println(packet.node_id);
    }
  }

  // Acotar el trabajo serie para atender el apagado de pulsos en cada loop.
  uint8_t serial_budget = 32;
  while (serial_budget-- > 0 && Serial.available()) {
    const char c = static_cast<char>(Serial.read());
    if (c == '\r' || c == '\n') {
      if (command_invalid_) {
        Serial.println("[SELFTEST] Enter 0..13 or t");
        command_length_ = 0;
        command_invalid_ = false;
        continue;
      }
      if (command_length_ == 0) continue;
      command_[command_length_] = '\0';
      if (command_[0] == 't' && command_[1] == '\0') {
#if IOP_SELF_TEST_ALLOW_RF_TX
        if (selected_ == 12 && lora.available()) {
          LocalNodeStatus status{};
          status.node_id = config::node::current().node_id;
          status.role = config::node::current().role;
          status.state = ControlState::NEUTRAL_IDLE;
          status.lora_ready = true;
          status.self_test_active = true;
          const StatePacket packet = makeStatePacket(status, MessageType::SELF_TEST_PING, 1, now_ms);
          Serial.println(lora.sendPacket(packet) ? "[SELFTEST] LORA TX .... OK" : "[SELFTEST] LORA TX .... FAIL");
        } else Serial.println("[SELFTEST] Select 12 and verify LoRa init first");
#else
        Serial.println("[SELFTEST] TX disabled at build time");
#endif
      } else {
        const int value = atoi(command_);
        bool digits_only = true;
        for (uint8_t i = 0; i < command_length_; ++i)
          digits_only = digits_only && command_[i] >= '0' && command_[i] <= '9';
        if (digits_only && value >= 0 && value <= 13)
          select(static_cast<uint8_t>(value), now_ms, display, outputs, buzzer);
        else Serial.println("[SELFTEST] Enter 0..13 or t");
      }
      command_length_ = 0;
      if (!enabled_) return;  // No procesar salidas despues de salir del self-test.
    } else if (command_length_ < sizeof(command_) - 1U) {
      command_[command_length_++] = c;
    } else {
      command_invalid_ = true;
    }
  }
}

}  // namespace iop
