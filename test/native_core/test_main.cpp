#include <unity.h>

#include "config/game_config.h"
#include "config/node_config.h"
#include "core/protocol.h"
#include "core/state_machine.h"

using namespace iop;

void test_protocol_checksum_roundtrip() {
  LocalNodeStatus status{};
  status.node_id = config::node::current().node_id;
  status.role = config::node::current().role;
  status.state = ControlState::BLUE_OWNED;
  status.owner = Team::Blue;
  status.active_team = Team::None;
  status.capture_progress_percent = 100;
  status.token_count = 87;
  status.logical_tick = 42;
  status.display_ready = true;
  status.lora_ready = true;

  StatePacket packet = makeStatePacket(status, MessageType::STATE_SNAPSHOT, 12345);
  TEST_ASSERT_TRUE(validatePacket(packet));

  packet.checksum ^= 0x01;
  TEST_ASSERT_FALSE(validatePacket(packet));
}

void test_state_machine_capture_path() {
  StateMachine machine;
  LocalNodeStatus status{};
  machine.begin(status, 0);

  SystemEvent pressed{};
  pressed.type = SystemEventType::ButtonPressed;
  pressed.team = Team::Blue;
  auto transition = machine.handleEvent(pressed, 10, status);
  TEST_ASSERT_TRUE(transition.state_changed);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ControlState::BLUE_CAPTURING),
                          static_cast<uint8_t>(status.state));

  SystemEvent hold{};
  hold.type = SystemEventType::HoldThresholdReached;
  hold.team = Team::Blue;
  transition = machine.handleEvent(hold, config::node::current().capture_hold_ms, status);
  TEST_ASSERT_TRUE(transition.entered_capture_signal);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ControlState::SIGNALING_CAPTURE_COMPLETE),
                          static_cast<uint8_t>(status.state));

  transition = machine.tick(config::node::current().capture_hold_ms +
                                config::game::kCaptureCompleteSignalMs + 1,
                            status);
  TEST_ASSERT_TRUE(transition.state_changed);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ControlState::BLUE_OWNED),
                          static_cast<uint8_t>(status.state));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_protocol_checksum_roundtrip);
  RUN_TEST(test_state_machine_capture_path);
  return UNITY_END();
}
