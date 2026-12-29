#include <unity.h>

#include "config/game_config.h"
#include "config/node_config.h"
#include "core/distributed_state.h"
#include "core/game_logic.h"
#include "core/game_mode_engine.h"
#include "core/local_mode_selector.h"
#include "core/match_config.h"
#include "core/protocol.h"
#include "core/state_machine.h"

using namespace iop;

void setUp() {}

void tearDown() {}

namespace {

void configureFreshRemote(RemoteNodeStatus& remote, const uint8_t node_id, const Team owner,
                          const ControlState state) {
  remote = RemoteNodeStatus{};
  remote.node_id = node_id;
  remote.health = NodeConnectivityState::Fresh;
  remote.owner = owner;
  remote.state = state;
  remote.ever_seen = true;
}

void configureEscalationMap(MatchConfig& match_config, const uint8_t active_node_count,
                            const uint32_t superiority_hold_ms = 1000U,
                            const uint32_t disable_warning_ms = 250U) {
  buildDefaultMatchConfig(match_config, 1, NodeRole::Point);
  setGameMode(match_config, GameModeType::ESCALATION);
  setActiveNodeCount(match_config, active_node_count);
  match_config.small_map_threshold = 3U;
  match_config.superiority_hold_ms = superiority_hold_ms;
  match_config.disable_warning_ms = disable_warning_ms;
}

}  // namespace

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

  StatePacket packet =
      makeStatePacket(status, MessageType::STATE_SNAPSHOT, 7, 12345, &match_config);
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

  const RemoteNodeStatus& slot = distributed.remoteStatuses()[remoteIndexFromNodeId(3)];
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
  configureFreshRemote(remotes[remoteIndexFromNodeId(2)], 2, Team::Blue,
                       ControlState::BLUE_OWNED);
  configureFreshRemote(remotes[remoteIndexFromNodeId(3)], 3, Team::Red, ControlState::RED_OWNED);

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
                          static_cast<uint8_t>(engine.state().global_quality));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GlobalSuperiorityState::Degraded),
                          static_cast<uint8_t>(engine.state().superiority));
}

void test_escalation_small_map_wins_on_two_of_three() {
  MatchConfig match_config{};
  configureEscalationMap(match_config, 3);

  LocalNodeStatus local{};
  local.node_id = 1;
  local.role = NodeRole::Point;
  local.state = ControlState::BLUE_OWNED;
  local.owner = Team::Blue;

  RemoteNodeStatus remotes[constants::kMaxNetworkNodes]{};
  configureFreshRemote(remotes[remoteIndexFromNodeId(2)], 2, Team::Blue,
                       ControlState::BLUE_OWNED);
  configureFreshRemote(remotes[remoteIndexFromNodeId(3)], 3, Team::Red, ControlState::RED_OWNED);

  GameModeEngine engine;
  engine.begin(match_config, 1, 0);
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 0));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(MatchStateQuality::Complete),
                          static_cast<uint8_t>(engine.state().global_quality));
  TEST_ASSERT_EQUAL_UINT8(3, engine.state().effective_active_node_count);
  TEST_ASSERT_EQUAL_UINT8(0, engine.state().disabled_nodes);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(Team::None),
                          static_cast<uint8_t>(engine.state().superiority_owner));
  TEST_ASSERT_EQUAL_UINT32(0, engine.state().superiority_hold_elapsed_ms);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(Team::Blue),
                          static_cast<uint8_t>(engine.state().winner));
}

void test_escalation_disables_first_rival_objective_after_sustained_superiority() {
  MatchConfig match_config{};
  configureEscalationMap(match_config, 5, 1000U, 250U);

  LocalNodeStatus local{};
  local.node_id = 1;
  local.role = NodeRole::Point;
  local.state = ControlState::BLUE_OWNED;
  local.owner = Team::Blue;

  RemoteNodeStatus remotes[constants::kMaxNetworkNodes]{};
  configureFreshRemote(remotes[remoteIndexFromNodeId(2)], 2, Team::Blue,
                       ControlState::BLUE_OWNED);
  configureFreshRemote(remotes[remoteIndexFromNodeId(3)], 3, Team::Red, ControlState::RED_OWNED);
  configureFreshRemote(remotes[remoteIndexFromNodeId(4)], 4, Team::Red, ControlState::RED_OWNED);
  configureFreshRemote(remotes[remoteIndexFromNodeId(5)], 5, Team::Blue,
                       ControlState::BLUE_OWNED);

  GameModeEngine engine;
  engine.begin(match_config, 1, 0);
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 0));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(Team::Blue),
                          static_cast<uint8_t>(engine.state().superiority_owner));
  TEST_ASSERT_EQUAL_UINT8(3, engine.state().blue_owned_nodes);
  TEST_ASSERT_EQUAL_UINT8(2, engine.state().red_owned_nodes);
  TEST_ASSERT_EQUAL_UINT8(3, engine.state().pending_disable_target_node_id);

  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 800));
  TEST_ASSERT_EQUAL_UINT32(800, engine.state().superiority_hold_elapsed_ms);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ObjectiveAvailability::WarningDisable),
                          static_cast<uint8_t>(objectiveAvailabilityForNode(engine.state(), 3)));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ObjectiveAvailability::Active),
                          static_cast<uint8_t>(objectiveAvailabilityForNode(engine.state(), 4)));

  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 1000));
  TEST_ASSERT_EQUAL_UINT32(0, engine.state().superiority_hold_elapsed_ms);
  TEST_ASSERT_EQUAL_UINT8(4, engine.state().effective_active_node_count);
  TEST_ASSERT_EQUAL_UINT8(1, engine.state().disabled_nodes);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ObjectiveAvailability::Disabled),
                          static_cast<uint8_t>(objectiveAvailabilityForNode(engine.state(), 3)));
  TEST_ASSERT_EQUAL_UINT8(4, engine.state().pending_disable_target_node_id);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(Team::None),
                          static_cast<uint8_t>(engine.state().winner));
}

void test_escalation_resets_hold_when_superiority_is_lost() {
  MatchConfig match_config{};
  configureEscalationMap(match_config, 5, 1000U, 250U);

  LocalNodeStatus local{};
  local.node_id = 1;
  local.role = NodeRole::Point;
  local.state = ControlState::BLUE_OWNED;
  local.owner = Team::Blue;

  RemoteNodeStatus remotes[constants::kMaxNetworkNodes]{};
  configureFreshRemote(remotes[remoteIndexFromNodeId(2)], 2, Team::Blue,
                       ControlState::BLUE_OWNED);
  configureFreshRemote(remotes[remoteIndexFromNodeId(3)], 3, Team::Red, ControlState::RED_OWNED);
  configureFreshRemote(remotes[remoteIndexFromNodeId(4)], 4, Team::Red, ControlState::RED_OWNED);
  configureFreshRemote(remotes[remoteIndexFromNodeId(5)], 5, Team::Blue,
                       ControlState::BLUE_OWNED);

  GameModeEngine engine;
  engine.begin(match_config, 1, 0);
  engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 0);
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 600));
  TEST_ASSERT_EQUAL_UINT32(600, engine.state().superiority_hold_elapsed_ms);

  remotes[remoteIndexFromNodeId(5)].owner = Team::None;
  remotes[remoteIndexFromNodeId(5)].state = ControlState::NEUTRAL_IDLE;
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 700));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(Team::None),
                          static_cast<uint8_t>(engine.state().superiority_owner));
  TEST_ASSERT_EQUAL_UINT32(0, engine.state().superiority_hold_elapsed_ms);
  TEST_ASSERT_EQUAL_UINT8(constants::kInvalidNodeId, engine.state().pending_disable_target_node_id);

  remotes[remoteIndexFromNodeId(5)].owner = Team::Blue;
  remotes[remoteIndexFromNodeId(5)].state = ControlState::BLUE_OWNED;
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 900));
  TEST_ASSERT_EQUAL_UINT32(0, engine.state().superiority_hold_elapsed_ms);
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 1700));
  TEST_ASSERT_EQUAL_UINT32(800, engine.state().superiority_hold_elapsed_ms);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ObjectiveAvailability::WarningDisable),
                          static_cast<uint8_t>(objectiveAvailabilityForNode(engine.state(), 3)));
}

void test_escalation_freezes_disable_progress_while_global_state_is_degraded() {
  MatchConfig match_config{};
  configureEscalationMap(match_config, 5, 1000U, 250U);

  LocalNodeStatus local{};
  local.node_id = 1;
  local.role = NodeRole::Point;
  local.state = ControlState::BLUE_OWNED;
  local.owner = Team::Blue;

  RemoteNodeStatus remotes[constants::kMaxNetworkNodes]{};
  configureFreshRemote(remotes[remoteIndexFromNodeId(2)], 2, Team::Blue,
                       ControlState::BLUE_OWNED);
  configureFreshRemote(remotes[remoteIndexFromNodeId(3)], 3, Team::Red, ControlState::RED_OWNED);
  configureFreshRemote(remotes[remoteIndexFromNodeId(4)], 4, Team::Red, ControlState::RED_OWNED);
  configureFreshRemote(remotes[remoteIndexFromNodeId(5)], 5, Team::Blue,
                       ControlState::BLUE_OWNED);

  GameModeEngine engine;
  engine.begin(match_config, 1, 0);
  engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 0);
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 600));
  TEST_ASSERT_EQUAL_UINT32(600, engine.state().superiority_hold_elapsed_ms);

  remotes[remoteIndexFromNodeId(3)].health = NodeConnectivityState::Offline;
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 1200));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(MatchStateQuality::Degraded),
                          static_cast<uint8_t>(engine.state().global_quality));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GlobalSuperiorityState::Degraded),
                          static_cast<uint8_t>(engine.state().superiority));
  TEST_ASSERT_EQUAL_UINT32(600, engine.state().superiority_hold_elapsed_ms);
  TEST_ASSERT_EQUAL_UINT8(constants::kInvalidNodeId, engine.state().pending_disable_target_node_id);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ObjectiveAvailability::Active),
                          static_cast<uint8_t>(objectiveAvailabilityForNode(engine.state(), 3)));

  remotes[remoteIndexFromNodeId(3)].health = NodeConnectivityState::Fresh;
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 1500));
  TEST_ASSERT_EQUAL_UINT32(600, engine.state().superiority_hold_elapsed_ms);
  TEST_ASSERT_TRUE(engine.update(match_config, local, remotes, constants::kMaxNetworkNodes, 1900));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ObjectiveAvailability::Disabled),
                          static_cast<uint8_t>(objectiveAvailabilityForNode(engine.state(), 3)));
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

void test_hill_accumulates_per_team_and_latches_victory() {
  MatchConfig config{};
  buildDefaultMatchConfig(config, 1, NodeRole::Point);
  setGameMode(config, GameModeType::KING_OF_THE_HILL);
  setActiveNodeCount(config, 2);
  config.hill_hold_ms = 1000;
  LocalNodeStatus hill{};
  hill.node_id = 1;
  GameModeEngine engine;
  const uint32_t start = UINT32_MAX - 100U;
  engine.begin(config, hill.node_id, start);
  hill.owner = Team::Blue;
  engine.update(config, hill, nullptr, 0, start);
  hill.owner = Team::None;
  engine.update(config, hill, nullptr, 0, start + 450);
  TEST_ASSERT_EQUAL_UINT32(450, engine.state().progress.blue_hold_ms);
  TEST_ASSERT_FALSE(engine.state().progress.running);
  hill.owner = Team::Red;
  engine.update(config, hill, nullptr, 0, start + 700);
  hill.owner = Team::Blue;
  engine.update(config, hill, nullptr, 0, start + 900);
  engine.update(config, hill, nullptr, 0, start + 1450);
  TEST_ASSERT_EQUAL_UINT32(200, engine.state().progress.red_hold_ms);
  TEST_ASSERT_EQUAL_UINT32(1000, engine.state().progress.blue_hold_ms);
  TEST_ASSERT_EQUAL_UINT8(int(Team::Blue), int(engine.state().winner));
  TEST_ASSERT_FALSE(engine.state().local_node_capturable);
  hill.owner = Team::Red;
  engine.update(config, hill, nullptr, 0, start + 3000);
  TEST_ASSERT_EQUAL_UINT8(int(Team::Blue), int(engine.state().winner));
  TEST_ASSERT_EQUAL_UINT32(200, engine.state().progress.red_hold_ms);

  GameModeEngine observer;
  LocalNodeStatus second{};
  second.node_id = 2;
  second.owner = Team::Red;
  observer.begin(config, second.node_id, start);
  observer.update(config, second, nullptr, 0, start + 3000);
  TEST_ASSERT_FALSE(observer.state().local_node_capturable);
  TEST_ASSERT_EQUAL_UINT8(int(Team::None), int(observer.state().winner));
  observer.update(config, second, nullptr, 0, start + 3000, &engine.state().progress);
  TEST_ASSERT_EQUAL_UINT8(int(Team::Blue), int(observer.state().winner));
}

void test_rush_advances_only_current_sector_and_pauses_when_link_is_incompatible() {
  MatchConfig config{};
  buildDefaultMatchConfig(config, 1, NodeRole::Point);
  setGameMode(config, GameModeType::RUSH_OR_SECTOR);
  setActiveNodeCount(config, 2);
  config.rush_duration_ms = 1000;
  LocalNodeStatus first{};
  first.node_id = 1;
  RemoteNodeStatus second{};
  configureFreshRemote(second, 2, Team::Red, ControlState::RED_OWNED);
  second.advertised_game_mode = config.game_mode;
  second.advertised_active_node_count = config.active_node_count;
  second.config_revision = config.config_revision;
  GameModeEngine engine;
  engine.begin(config, first.node_id, 0);
  engine.update(config, first, nullptr, 0, 100);
  TEST_ASSERT_FALSE(engine.state().local_node_capturable);
  engine.update(config, first, &second, 1, 200);
  TEST_ASSERT_TRUE(engine.state().local_node_capturable);
  first.owner = Team::Blue;
  engine.update(config, first, &second, 1, 400);
  TEST_ASSERT_EQUAL_UINT8(1, engine.state().progress.rush_sectors_taken);
  TEST_ASSERT_EQUAL_UINT32(800, engine.state().progress.rush_remaining_ms);
  TEST_ASSERT_FALSE(engine.state().local_node_capturable);
  TEST_ASSERT_EQUAL_UINT8(int(ObjectiveAvailability::Disabled),
                         int(objectiveAvailabilityForNode(engine.state(), 1)));

  ++second.config_revision;
  engine.update(config, first, &second, 1, 500);
  TEST_ASSERT_FALSE(engine.state().progress.running);
  TEST_ASSERT_EQUAL_UINT32(800, engine.state().progress.rush_remaining_ms);
  --second.config_revision;
  engine.update(config, first, &second, 1, 5000);
  TEST_ASSERT_TRUE(engine.state().progress.running);
  TEST_ASSERT_EQUAL_UINT32(800, engine.state().progress.rush_remaining_ms);
  second.owner = Team::Blue;
  engine.update(config, first, &second, 1, 5100);
  TEST_ASSERT_EQUAL_UINT8(2, engine.state().progress.rush_sectors_taken);
  TEST_ASSERT_EQUAL_UINT8(int(Team::Blue), int(engine.state().winner));
  TEST_ASSERT_FALSE(engine.state().progress.running);
}

void test_rush_exact_deadline_awards_defenders() {
  MatchConfig config{};
  buildDefaultMatchConfig(config, 1, NodeRole::Point);
  setGameMode(config, GameModeType::RUSH_OR_SECTOR);
  setActiveNodeCount(config, 1);
  config.rush_duration_ms = 100;
  LocalNodeStatus first{};
  first.node_id = 1;
  GameModeEngine engine;
  engine.begin(config, first.node_id, 0);
  engine.update(config, first, nullptr, 0, 0);
  first.owner = Team::Blue;
  engine.update(config, first, nullptr, 0, 100);
  TEST_ASSERT_EQUAL_UINT8(int(Team::Red), int(engine.state().winner));
  TEST_ASSERT_EQUAL_UINT8(0, engine.state().progress.rush_sectors_taken);
  TEST_ASSERT_FALSE(engine.state().local_node_capturable);
}

void test_match_progress_uses_separate_replication_and_rejects_wrong_authority() {
  MatchConfig config{};
  buildDefaultMatchConfig(config, 2, NodeRole::Point);
  setGameMode(config, GameModeType::KING_OF_THE_HILL);
  setActiveNodeCount(config, 3);
  config.hill_hold_ms = 86400000;
  LocalNodeStatus hill{};
  hill.node_id = 1;
  hill.owner = Team::Red;
  DistributedState distributed;
  distributed.begin(2, config, true, true, 0);
  auto packet = makeStatePacket(hill, MessageType::HEARTBEAT, 65534, 100, &config);
  distributed.applyPacket(packet, 100);
  auto update = makeStatePacket(hill, MessageType::MODE_PROGRESS, 65535, 101, &config);
  MatchProgress progress{};
  progress.blue_hold_ms = 1234;
  progress.red_hold_ms = 87654321;
  writeModeProgress(update, progress);
  TEST_ASSERT_FALSE(distributed.applyPacket(update, 101));
  progress.red_hold_ms = 85654321;
  writeModeProgress(update, progress);
  TEST_ASSERT_TRUE(distributed.applyPacket(update, 101));
  TEST_ASSERT_NOT_NULL(distributed.matchProgress(101));
  TEST_ASSERT_EQUAL_UINT32(85654321, distributed.matchProgress(101)->red_hold_ms);
  TEST_ASSERT_EQUAL_UINT8(int(Team::Red), int(distributed.remoteStatuses()[0].owner));
  TEST_ASSERT_EQUAL_UINT16(65534, distributed.remoteStatuses()[0].last_sequence);
  TEST_ASSERT_FALSE(distributed.applyPacket(update, 102));
  update.sequence = 0;
  update.uptime_ms = 103;
  finalizePacket(update);
  TEST_ASSERT_TRUE(distributed.applyPacket(update, 103));
  update.sequence = 1;
  update.node_id = 3;
  finalizePacket(update);
  TEST_ASSERT_FALSE(distributed.applyPacket(update, 104));
  TEST_ASSERT_NULL(distributed.matchProgress(103 + config::node::current().distributed.remote_stale_threshold_ms + 1));
}

void test_capture_block_cancels_hold_and_requires_release_before_unlock() {
  GameLogic game;
  LocalGameParameters parameters{};
  parameters.capture_hold_ms = 300;
  game.begin(0, parameters);
  ButtonSnapshot blue{};
  blue.blue_pressed = blue.blue_edge_pressed = true;
  game.update(5, blue);
  TEST_ASSERT_TRUE(isProgressState(game.localStatus().state));
  blue.blue_edge_pressed = false;
  blue.blue_held_ms = 305;
  game.update(310, blue, 0, false);
  game.update(320, blue);
  TEST_ASSERT_EQUAL_UINT8(int(ControlState::NEUTRAL_IDLE), int(game.localStatus().state));
  game.update(330, ButtonSnapshot{});
  blue.blue_edge_pressed = true;
  blue.blue_held_ms = 0;
  game.update(340, blue);
  blue.blue_edge_pressed = false;
  blue.blue_held_ms = 300;
  game.update(640, blue);
  TEST_ASSERT_EQUAL_UINT8(int(Team::Blue), int(game.localStatus().owner));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_protocol_checksum_roundtrip);
  RUN_TEST(test_state_machine_capture_path);
  RUN_TEST(test_distributed_state_tracks_remote_timeout_and_recovery);
  RUN_TEST(test_distributed_state_rejects_older_snapshot);
  RUN_TEST(test_game_mode_engine_calculates_conquest_superiority);
  RUN_TEST(test_game_mode_engine_degrades_when_active_node_missing);
  RUN_TEST(test_escalation_small_map_wins_on_two_of_three);
  RUN_TEST(test_escalation_disables_first_rival_objective_after_sustained_superiority);
  RUN_TEST(test_escalation_resets_hold_when_superiority_is_lost);
  RUN_TEST(test_escalation_freezes_disable_progress_while_global_state_is_degraded);
  RUN_TEST(test_local_mode_selector_cycles_mode_and_confirms);
  RUN_TEST(test_hill_accumulates_per_team_and_latches_victory);
  RUN_TEST(test_rush_advances_only_current_sector_and_pauses_when_link_is_incompatible);
  RUN_TEST(test_rush_exact_deadline_awards_defenders);
  RUN_TEST(test_match_progress_uses_separate_replication_and_rejects_wrong_authority);
  RUN_TEST(test_capture_block_cancels_hold_and_requires_release_before_unlock);
  return UNITY_END();
}
