#include <unity.h>

#include "core/distributed_state.h"
#include "core/game_mode_engine.h"
#include "core/local_mode_selector.h"
#include "core/match_config.h"
#include "config/game_config.h"
#include "config/node_config.h"
#include "core/protocol.h"
#include "core/state_machine.h"

using namespace iop;

void setUp() {}

void tearDown() {}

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

  MatchConfig match_config{};
  buildDefaultMatchConfig(match_config, status.node_id, status.role);

  StatePacket packet = makeStatePacket(status, MessageType::STATE_SNAPSHOT, 7, 12345, &match_config);
  TEST_ASSERT_TRUE(validatePacket(packet));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(MessageType::STATE_SNAPSHOT), packet.message_type);
  TEST_ASSERT_EQUAL_UINT16(7, packet.sequence);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(match_config.game_mode), packet.match_game_mode);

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

void test_distributed_state_tracks_remote_timeout_and_recovery() {
  MatchConfig match_config{};
  buildDefaultMatchConfig(match_config, config::node::current().node_id, NodeRole::Point);

  DistributedState distributed;
  distributed.begin(config::node::current().node_id, match_config, true, true, 0);

  LocalNodeStatus remote{};
  remote.node_id = 2;
  remote.role = NodeRole::Point;
  remote.state = ControlState::BLUE_OWNED;
  remote.owner = Team::Blue;
  remote.capture_progress_percent = 100;
  remote.token_count = 55;
  remote.logical_tick = 3;
  remote.lora_ready = true;

  const StatePacket snapshot =
      makeStatePacket(remote, MessageType::STATE_SNAPSHOT, 2, 100, &match_config);
  TEST_ASSERT_TRUE(distributed.applyPacket(snapshot, 100));

  const RemoteNodeStatus& first_slot =
      distributed.remoteStatuses()[remoteIndexFromNodeId(remote.node_id)];
  TEST_ASSERT_TRUE(first_slot.online);
  TEST_ASSERT_TRUE(first_slot.ever_seen);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(NodeConnectivityState::Fresh),
                          static_cast<uint8_t>(first_slot.health));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ControlState::BLUE_OWNED),
                          static_cast<uint8_t>(first_slot.state));

  TEST_ASSERT_TRUE(distributed.reviewTimeouts(
      100 + config::node::current().distributed.remote_stale_threshold_ms + 1));
  const RemoteNodeStatus& stale_slot =
      distributed.remoteStatuses()[remoteIndexFromNodeId(remote.node_id)];
  TEST_ASSERT_TRUE(stale_slot.online);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(NodeConnectivityState::Stale),
                          static_cast<uint8_t>(stale_slot.health));

  TEST_ASSERT_TRUE(distributed.reviewTimeouts(
      100 + config::node::current().distributed.remote_timeout_ms + 1));
  const RemoteNodeStatus& offline_slot =
      distributed.remoteStatuses()[remoteIndexFromNodeId(remote.node_id)];
  TEST_ASSERT_FALSE(offline_slot.online);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(NodeConnectivityState::Offline),
                          static_cast<uint8_t>(offline_slot.health));

  remote.logical_tick = 4;
  const StatePacket recovery =
      makeStatePacket(remote, MessageType::HEARTBEAT, 3,
                      100 + config::node::current().distributed.remote_timeout_ms + 20,
                      &match_config);
  TEST_ASSERT_TRUE(distributed.applyPacket(
      recovery, 100 + config::node::current().distributed.remote_timeout_ms + 20));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(RemoteEventType::CommRecovered),
                          static_cast<uint8_t>(distributed.lastRemoteEvent().type));
}

void test_distributed_state_rejects_older_snapshot() {
  MatchConfig match_config{};
  buildDefaultMatchConfig(match_config, config::node::current().node_id, NodeRole::Point);

  DistributedState distributed;
  distributed.begin(config::node::current().node_id, match_config, true, true, 0);

  LocalNodeStatus remote{};
  remote.node_id = 3;
  remote.role = NodeRole::Point;
  remote.state = ControlState::RED_OWNED;
  remote.owner = Team::Red;
  remote.logical_tick = 10;
  remote.token_count = 20;

  const StatePacket current_packet =
      makeStatePacket(remote, MessageType::STATE_SNAPSHOT, 10, 200, &match_config);
  TEST_ASSERT_TRUE(distributed.applyPacket(current_packet, 200));

  remote.state = ControlState::NEUTRAL_IDLE;
  remote.owner = Team::None;
  remote.logical_tick = 9;
  const StatePacket older_packet =
      makeStatePacket(remote, MessageType::STATE_SNAPSHOT, 9, 150, &match_config);
  TEST_ASSERT_FALSE(distributed.applyPacket(older_packet, 220));

  const RemoteNodeStatus& slot =
      distributed.remoteStatuses()[remoteIndexFromNodeId(3)];
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ControlState::RED_OWNED),
                          static_cast<uint8_t>(slot.state));
  TEST_ASSERT_EQUAL_UINT32(10, slot.logical_tick);
}

void test_game_mode_engine_calculates_conquest_superiority() {
  MatchConfig match_config{};
  buildDefaultMatchConfig(match_config, 1, NodeRole::Point);
  setGameMode(match_config, GameModeType::CONQUEST_SUPERIORITY);
  setActiveNodeCount(match_config, 3);

  LocalNodeStatus local{};
  local.node_id = 1;
  local.role = NodeRole::Point;
  local.state = ControlState::BLUE_OWNED;
  local.owner = Team::Blue;

  RemoteNodeStatus remotes[constants::kMaxNetworkNodes]{};
  remotes[remoteIndexFromNodeId(2)].node_id = 2;
  remotes[remoteIndexFromNodeId(2)].health = NodeConnectivityState::Fresh;
  remotes[remoteIndexFromNodeId(2)].owner = Team::Blue;
  remotes[remoteIndexFromNodeId(2)].state = ControlState::BLUE_OWNED;
  remotes[remoteIndexFromNodeId(2)].ever_seen = true;

  remotes[remoteIndexFromNodeId(3)].node_id = 3;
  remotes[remoteIndexFromNodeId(3)].health = NodeConnectivityState::Fresh;
  remotes[remoteIndexFromNodeId(3)].owner = Team::Red;
  remotes[remoteIndexFromNodeId(3)].state = ControlState::RED_OWNED;
  remotes[remoteIndexFromNodeId(3)].ever_seen = true;

  GameModeEngine engine;
  engine.begin(match_config, 1, 0);
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 0));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GlobalSuperiorityState::Blue),
                          static_cast<uint8_t>(engine.state().superiority));
  TEST_ASSERT_EQUAL_UINT8(2, engine.state().blue_owned_nodes);
  TEST_ASSERT_EQUAL_UINT8(1, engine.state().red_owned_nodes);
}

void test_game_mode_engine_degrades_when_active_node_missing() {
  MatchConfig match_config{};
  buildDefaultMatchConfig(match_config, 1, NodeRole::Point);
  setGameMode(match_config, GameModeType::CONQUEST_SUPERIORITY);
  setActiveNodeCount(match_config, 3);

  LocalNodeStatus local{};
  local.node_id = 1;
  local.role = NodeRole::Point;
  local.state = ControlState::BLUE_OWNED;
  local.owner = Team::Blue;

  RemoteNodeStatus remotes[constants::kMaxNetworkNodes]{};
  remotes[remoteIndexFromNodeId(2)].node_id = 2;
  remotes[remoteIndexFromNodeId(2)].health = NodeConnectivityState::Offline;
  remotes[remoteIndexFromNodeId(2)].owner = Team::Blue;

  GameModeEngine engine;
  engine.begin(match_config, 1, 0);
  engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 0);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(MatchStateQuality::Degraded),
                          static_cast<uint8_t>(engine.state().quality));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GlobalSuperiorityState::Degraded),
                          static_cast<uint8_t>(engine.state().superiority));
}

void test_game_mode_engine_tracks_escalation_score_and_winner() {
  MatchConfig match_config{};
  buildDefaultMatchConfig(match_config, 1, NodeRole::Point);
  setActiveNodeCount(match_config, 3);

  LocalNodeStatus local{};
  local.node_id = 1;
  local.role = NodeRole::Point;
  local.state = ControlState::NEUTRAL_IDLE;
  local.owner = Team::None;

  RemoteNodeStatus remotes[constants::kMaxNetworkNodes]{};
  remotes[remoteIndexFromNodeId(2)].node_id = 2;
  remotes[remoteIndexFromNodeId(2)].health = NodeConnectivityState::Fresh;
  remotes[remoteIndexFromNodeId(2)].state = ControlState::NEUTRAL_IDLE;
  remotes[remoteIndexFromNodeId(2)].owner = Team::None;
  remotes[remoteIndexFromNodeId(2)].ever_seen = true;

  remotes[remoteIndexFromNodeId(3)].node_id = 3;
  remotes[remoteIndexFromNodeId(3)].health = NodeConnectivityState::Fresh;
  remotes[remoteIndexFromNodeId(3)].state = ControlState::NEUTRAL_IDLE;
  remotes[remoteIndexFromNodeId(3)].owner = Team::None;
  remotes[remoteIndexFromNodeId(3)].ever_seen = true;

  GameModeEngine engine;
  engine.begin(match_config, 1, 0);
  engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 0);

  local.state = ControlState::BLUE_OWNED;
  local.owner = Team::Blue;
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 10));
  TEST_ASSERT_EQUAL_UINT8(1, engine.state().blue_score);
  TEST_ASSERT_EQUAL_UINT8(0, engine.state().red_score);
  TEST_ASSERT_EQUAL_UINT8(3, engine.state().winning_score);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(Team::None),
                          static_cast<uint8_t>(engine.state().winner));

  remotes[remoteIndexFromNodeId(2)].state = ControlState::RED_OWNED;
  remotes[remoteIndexFromNodeId(2)].owner = Team::Red;
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 20));
  TEST_ASSERT_EQUAL_UINT8(1, engine.state().blue_score);
  TEST_ASSERT_EQUAL_UINT8(1, engine.state().red_score);

  remotes[remoteIndexFromNodeId(2)].health = NodeConnectivityState::Offline;
  engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 30);
  remotes[remoteIndexFromNodeId(2)].health = NodeConnectivityState::Fresh;
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 40));
  TEST_ASSERT_EQUAL_UINT8(1, engine.state().red_score);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(MatchStateQuality::Complete),
                          static_cast<uint8_t>(engine.state().quality));

  local.state = ControlState::NEUTRAL_IDLE;
  local.owner = Team::None;
  engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 50);
  local.state = ControlState::BLUE_OWNED;
  local.owner = Team::Blue;
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 60));
  TEST_ASSERT_EQUAL_UINT8(2, engine.state().blue_score);

  remotes[remoteIndexFromNodeId(3)].state = ControlState::BLUE_OWNED;
  remotes[remoteIndexFromNodeId(3)].owner = Team::Blue;
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 70));
  TEST_ASSERT_EQUAL_UINT8(3, engine.state().blue_score);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(Team::Blue),
                          static_cast<uint8_t>(engine.state().winner));
}

void test_local_mode_selector_cycles_mode_and_confirms() {
  MatchConfig match_config{};
  buildDefaultMatchConfig(match_config, 1, NodeRole::Point);

  LocalModeSelector selector;
  selector.begin(true);
  selector.open(match_config, 0);
  TEST_ASSERT_TRUE(selector.active());

  ButtonSnapshot buttons{};
  buttons.blue_edge_pressed = true;
  selector.update(10, buttons);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GameModeType::CONQUEST_SUPERIORITY),
                          static_cast<uint8_t>(selector.workingConfig().game_mode));

  buttons = ButtonSnapshot{};
  buttons.red_edge_pressed = true;
  selector.update(20, buttons);
  buttons = ButtonSnapshot{};
  buttons.red_edge_pressed = true;
  selector.update(30, buttons);
  buttons = ButtonSnapshot{};
  buttons.red_edge_pressed = true;
  selector.update(40, buttons);

  buttons = ButtonSnapshot{};
  buttons.blue_edge_pressed = true;
  selector.update(50, buttons);

  MatchConfig confirmed{};
  TEST_ASSERT_TRUE(selector.consumeConfirmedConfig(confirmed));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GameModeType::CONQUEST_SUPERIORITY),
                          static_cast<uint8_t>(confirmed.game_mode));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_protocol_checksum_roundtrip);
  RUN_TEST(test_state_machine_capture_path);
  RUN_TEST(test_distributed_state_tracks_remote_timeout_and_recovery);
  RUN_TEST(test_distributed_state_rejects_older_snapshot);
  RUN_TEST(test_game_mode_engine_calculates_conquest_superiority);
  RUN_TEST(test_game_mode_engine_degrades_when_active_node_missing);
  RUN_TEST(test_game_mode_engine_tracks_escalation_score_and_winner);
  RUN_TEST(test_local_mode_selector_cycles_mode_and_confirms);
  return UNITY_END();
}
