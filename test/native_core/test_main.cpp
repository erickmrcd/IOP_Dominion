#include <unity.h>

#include "core/distributed_state.h"
#include "core/control_session.h"
#include "core/game_mode_engine.h"
#include "core/global_match_state.h"
#include "core/local_mode_selector.h"
#include "core/match_config.h"
#include "core/node_registry.h"
#include "config/game_config.h"
#include "config/node_config.h"
#include "core/protocol.h"
#include "core/state_machine.h"
#include "ui/ui_manager.h"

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

void test_control_session_applies_draft_and_queues_config_push() {
  MatchConfig match_config{};
  buildDefaultMatchConfig(match_config, 4, NodeRole::Organizer);

  ControlSession session;
  session.begin(4, NodeRole::Organizer, match_config, 0);

  TEST_ASSERT_TRUE(session.selectGameMode(GameModeType::KING_OF_THE_HILL, 10));
  TEST_ASSERT_TRUE(session.setActiveNodeCount(4, 20));
  TEST_ASSERT_TRUE(session.applyDraftLocal(30));
  TEST_ASSERT_TRUE(session.requestConfigPush(40));

  PendingControlMessage pending_message{};
  TEST_ASSERT_TRUE(session.consumePendingControlMessage(pending_message, 50));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(MessageType::CONFIG_PUSH),
                          static_cast<uint8_t>(pending_message.message_type));
  TEST_ASSERT_TRUE(validatePacket(pending_message.packet));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GameModeType::KING_OF_THE_HILL),
                          pending_message.packet.game_mode);
  TEST_ASSERT_EQUAL_UINT8(4, pending_message.packet.active_node_count);
}

void test_node_registry_builds_monitor_view() {
  MatchConfig match_config{};
  buildDefaultMatchConfig(match_config, 4, NodeRole::Organizer);

  LocalNodeStatus local{};
  local.node_id = 4;
  local.role = NodeRole::Organizer;
  local.display_ready = true;
  local.lora_ready = true;

  RemoteNodeStatus remotes[constants::kMaxNetworkNodes]{};
  remotes[remoteIndexFromNodeId(1)].node_id = 1;
  remotes[remoteIndexFromNodeId(1)].role = NodeRole::Point;
  remotes[remoteIndexFromNodeId(1)].health = NodeConnectivityState::Fresh;
  remotes[remoteIndexFromNodeId(1)].online = true;
  remotes[remoteIndexFromNodeId(1)].ever_seen = true;
  remotes[remoteIndexFromNodeId(1)].state = ControlState::BLUE_OWNED;
  remotes[remoteIndexFromNodeId(1)].owner = Team::Blue;
  remotes[remoteIndexFromNodeId(1)].last_seen_ms = 100;
  remotes[remoteIndexFromNodeId(1)].config_revision = match_config.config_revision;

  remotes[remoteIndexFromNodeId(2)].node_id = 2;
  remotes[remoteIndexFromNodeId(2)].role = NodeRole::Point;
  remotes[remoteIndexFromNodeId(2)].health = NodeConnectivityState::Offline;
  remotes[remoteIndexFromNodeId(2)].ever_seen = true;
  remotes[remoteIndexFromNodeId(2)].state = ControlState::RED_OWNED;
  remotes[remoteIndexFromNodeId(2)].owner = Team::Red;
  remotes[remoteIndexFromNodeId(2)].last_seen_ms = 10;
  remotes[remoteIndexFromNodeId(2)].config_revision = static_cast<uint16_t>(match_config.config_revision + 1U);

  NodeRegistry registry;
  registry.begin(4, NodeRole::Organizer);
  TEST_ASSERT_TRUE(registry.update(local, match_config, remotes, constants::kMaxNetworkNodes, 200));
  TEST_ASSERT_EQUAL_UINT8(1, registry.summary().fresh_nodes);
  TEST_ASSERT_EQUAL_UINT8(1, registry.summary().offline_nodes);
  TEST_ASSERT_TRUE(registry.summary().config_mismatch_detected);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(NodeRole::Organizer),
                          static_cast<uint8_t>(registry.entryById(4)->role));
}

void test_global_match_state_model_enriches_engine_state() {
  GlobalMatchState engine_state{};
  engine_state.game_mode = GameModeType::CONQUEST_SUPERIORITY;
  engine_state.quality = MatchStateQuality::Partial;
  engine_state.superiority = GlobalSuperiorityState::Blue;
  engine_state.blue_owned_nodes = 2;
  engine_state.red_owned_nodes = 1;

  NetworkHealthSummary network_summary{};
  network_summary.degraded = true;

  NodeRegistrySummary registry_summary{};
  registry_summary.fresh_nodes = 2;
  registry_summary.stale_nodes = 1;
  registry_summary.offline_nodes = 0;

  ControlSessionSnapshot session_snapshot{};
  session_snapshot.active_config.game_mode = GameModeType::CONQUEST_SUPERIORITY;
  session_snapshot.active_config.lifecycle_state = MatchLifecycleState::Ready;
  session_snapshot.active_config.topology_preset = TopologyPreset::Triangle;
  session_snapshot.has_pending_changes = true;
  session_snapshot.control_messages_enabled = true;
  session_snapshot.config_push_requested = true;

  GlobalMatchStateModel model;
  model.begin();
  TEST_ASSERT_TRUE(model.update(engine_state, network_summary, registry_summary, session_snapshot));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(MatchLifecycleState::Ready),
                          static_cast<uint8_t>(model.state().lifecycle_state));
  TEST_ASSERT_TRUE(model.state().pending_config_changes);
  TEST_ASSERT_TRUE(model.state().sync_pending);
  TEST_ASSERT_TRUE(model.state().network_unstable);
}

void test_ui_manager_navigates_between_organizer_screens() {
  MatchConfig match_config{};
  buildDefaultMatchConfig(match_config, 4, NodeRole::Organizer);

  ControlSession session;
  session.begin(4, NodeRole::Organizer, match_config, 0);

  GlobalMatchState global_state{};
  NodeRegistrySummary registry_summary{};
  NetworkHealthSummary network_summary{};
  LocalNodeStatus local{};
  local.node_id = 4;
  local.role = NodeRole::Organizer;

  UiManager ui_manager;
  ui_manager.begin();
  UiDataModel data_model{&session.snapshot(), nullptr, 0, &registry_summary, &global_state,
                         &network_summary, &local};

  TEST_ASSERT_TRUE(ui_manager.update(data_model, 100));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(UiScreenId::Dashboard),
                          static_cast<uint8_t>(ui_manager.frame().screen_id));

  TEST_ASSERT_TRUE(ui_manager.handleAction(UiNavigationAction::OpenMatchConfig, 200));
  TEST_ASSERT_TRUE(ui_manager.update(data_model, 250));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(UiScreenId::MatchConfig),
                          static_cast<uint8_t>(ui_manager.frame().screen_id));

  TEST_ASSERT_TRUE(ui_manager.handleAction(UiNavigationAction::QueueConfigPush, 300));
  TEST_ASSERT_TRUE(ui_manager.update(data_model, 400));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(UiScreenId::Confirm),
                          static_cast<uint8_t>(ui_manager.frame().screen_id));
}

void test_organizer_control_packet_roundtrip() {
  MatchConfig match_config{};
  buildDefaultMatchConfig(match_config, 4, NodeRole::Organizer);
  setGameMode(match_config, GameModeType::RUSH_OR_SECTOR);
  setActiveNodeCount(match_config, 4);

  OrganizerControlPacket packet =
      makeOrganizerControlPacket(match_config, MessageType::MATCH_START, 4, NodeRole::Organizer, 7,
                                 true);
  TEST_ASSERT_TRUE(validatePacket(packet));
  TEST_ASSERT_EQUAL_UINT16(7, packet.sequence);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(TopologyPreset::HubAndSpoke), packet.topology_preset);

  packet.checksum ^= 0x01;
  TEST_ASSERT_FALSE(validatePacket(packet));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_protocol_checksum_roundtrip);
  RUN_TEST(test_state_machine_capture_path);
  RUN_TEST(test_distributed_state_tracks_remote_timeout_and_recovery);
  RUN_TEST(test_distributed_state_rejects_older_snapshot);
  RUN_TEST(test_game_mode_engine_calculates_conquest_superiority);
  RUN_TEST(test_game_mode_engine_degrades_when_active_node_missing);
  RUN_TEST(test_local_mode_selector_cycles_mode_and_confirms);
  RUN_TEST(test_control_session_applies_draft_and_queues_config_push);
  RUN_TEST(test_node_registry_builds_monitor_view);
  RUN_TEST(test_global_match_state_model_enriches_engine_state);
  RUN_TEST(test_ui_manager_navigates_between_organizer_screens);
  RUN_TEST(test_organizer_control_packet_roundtrip);
  return UNITY_END();
}
