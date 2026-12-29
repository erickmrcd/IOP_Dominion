#include <unity.h>

#include "config/node_config.h"
#include "core/distributed_state.h"
#include "core/game_mode_engine.h"
#include "core/runtime_settings.h"
#include "core/local_relay.h"
#include "core/game_logic.h"
#include <array>

using namespace iop;

void setUp() { config::node::runtimeConfig() = config::node::makeCurrentNodeConfig(); }
void tearDown() {}

void test_provisioned_identity_rejects_reserved_and_out_of_match_ids() {
  TEST_ASSERT_FALSE(config::node::configureFieldIdentity(4, 4));
  TEST_ASSERT_FALSE(config::node::configureFieldIdentity(3, 2));
  TEST_ASSERT_FALSE(config::node::configureFieldIdentity(1, 0));
  TEST_ASSERT_FALSE(config::node::configureFieldIdentity(1, 8));
  TEST_ASSERT_EQUAL_UINT8(0, config::node::current().node_id);
  TEST_ASSERT_TRUE(config::node::configureFieldIdentity(8, 7));
  TEST_ASSERT_EQUAL_UINT8(8, config::node::current().node_id);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(NodeRole::Point),
                          static_cast<uint8_t>(config::node::current().role));
}

void test_field_topology_scales_without_capturing_organizer() {
  TEST_ASSERT_TRUE(config::node::configureFieldIdentity(5, 4));
  MatchConfig match{};
  buildDefaultMatchConfig(match, 5, NodeRole::Point);
  const uint8_t expected[] = {1, 2, 3, 5};
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, match.active_node_ids, 4);
  TEST_ASSERT_FALSE(isNodeActiveInMatch(match, 4));
  TEST_ASSERT_TRUE(isNodeEnabledForMode(match, 5));
  TEST_ASSERT_EQUAL_UINT8(4, match.active_node_count);
  RuntimeSettings settings{};
  buildDefaultRuntimeSettings(settings);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(GameModeType::CONQUEST_SUPERIORITY),
                          static_cast<uint8_t>(settings.mode));
  TEST_ASSERT_EQUAL_UINT8(4, settings.active_nodes);
  TEST_ASSERT_NULL(validateRuntimeSettings(settings));
  settings.active_nodes = 8;
  TEST_ASSERT_NOT_NULL(validateRuntimeSettings(settings));
}

void test_two_nodes_require_both_for_drain_and_freeze_on_link_loss() {
  TEST_ASSERT_TRUE(config::node::configureFieldIdentity(1, 2));
  MatchConfig match{};
  buildDefaultMatchConfig(match, 1, NodeRole::Point);
  LocalNodeStatus local{};
  local.node_id = 1; local.role = NodeRole::Point;
  local.state = ControlState::BLUE_OWNED; local.owner = Team::Blue;
  RemoteNodeStatus remotes[constants::kMaxNetworkNodes]{};
  auto& peer = remotes[remoteIndexFromNodeId(2)];
  peer.node_id = 2; peer.health = NodeConnectivityState::Fresh; peer.ever_seen = true;
  peer.owner = Team::Red; peer.state = ControlState::RED_OWNED;
  peer.config_revision = match.config_revision;
  peer.advertised_game_mode = match.game_mode;
  peer.advertised_active_node_count = 2;
  GameModeEngine engine;
  engine.begin(match, 1, 0);
  engine.update(match, local, remotes, constants::kMaxNetworkNodes, 0);
  engine.update(match, local, remotes, constants::kMaxNetworkNodes, 10000);
  TEST_ASSERT_EQUAL_UINT16(100, engine.state().red_tickets_remaining);
  peer.owner = Team::Blue; peer.state = ControlState::BLUE_OWNED;
  engine.update(match, local, remotes, constants::kMaxNetworkNodes, 10010);
  engine.update(match, local, remotes, constants::kMaxNetworkNodes, 15010);
  TEST_ASSERT_EQUAL_UINT16(99, engine.state().red_tickets_remaining);
  peer.health = NodeConnectivityState::Offline;
  engine.update(match, local, remotes, constants::kMaxNetworkNodes, 16000);
  engine.update(match, local, remotes, constants::kMaxNetworkNodes, 26000);
  TEST_ASSERT_EQUAL_UINT16(99, engine.state().red_tickets_remaining);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(MatchStateQuality::Degraded),
                          static_cast<uint8_t>(engine.state().global_quality));
}

void test_actual_wire_packets_recover_peer_and_ownership_in_both_directions() {
  config::node::configureFieldIdentity(1, 2);
  MatchConfig first{}, second{};
  buildDefaultMatchConfig(first, 1, NodeRole::Point);
  buildDefaultMatchConfig(second, 2, NodeRole::Point);
  DistributedState a, b;
  a.begin(1, first, true, true, 0); b.begin(2, second, true, true, 0);
  LocalNodeStatus local_a{}, local_b{};
  local_a.node_id = 1; local_a.role = NodeRole::Point; local_a.owner = Team::Blue;
  local_a.state = ControlState::BLUE_OWNED;
  local_b.node_id = 2; local_b.role = NodeRole::Point; local_b.owner = Team::Red;
  local_b.state = ControlState::RED_OWNED;
  auto packet = a.makePacket(local_a, first, MessageType::STATE_SNAPSHOT, 50);
  TEST_ASSERT_TRUE(validatePacket(packet)); TEST_ASSERT_TRUE(b.applyPacket(packet, 50));
  packet = b.makePacket(local_b, second, MessageType::STATE_SNAPSHOT, 100);
  TEST_ASSERT_TRUE(validatePacket(packet)); TEST_ASSERT_TRUE(a.applyPacket(packet, 100));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(Team::Red),
                          static_cast<uint8_t>(a.remoteStatuses()[1].owner));
  a.reviewTimeouts(100 + config::node::current().distributed.remote_timeout_ms + 1);
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(NodeConnectivityState::Offline),
                          static_cast<uint8_t>(a.remoteStatuses()[1].health));
  packet = b.makePacket(local_b, second, MessageType::HEARTBEAT, 10000);
  TEST_ASSERT_TRUE(a.applyPacket(packet, 10000));
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(NodeConnectivityState::Fresh),
                          static_cast<uint8_t>(a.remoteStatuses()[1].health));
}

void test_single_point_conquest_uses_local_node_two_and_drains_without_radio() {
  TEST_ASSERT_TRUE(config::node::configureFieldIdentity(2, 2));
  RuntimeSettings settings{};
  buildDefaultRuntimeSettings(settings);
  settings.active_nodes = 1;
  settings.team_tickets = 50;
  settings.drain_interval_ms = 18000;
  MatchConfig match{};
  buildDefaultMatchConfig(match, 2, NodeRole::Point);
  applyRuntimeSettingsToMatch(settings, match);
  TEST_ASSERT_EQUAL_UINT8(2, match.active_node_ids[0]);
  TEST_ASSERT_TRUE(isNodeEnabledForMode(match, 2));
  LocalNodeStatus status{};
  status.node_id = 2;
  status.owner = Team::Red;
  status.state = ControlState::RED_OWNED;
  GameModeEngine engine;
  engine.begin(match, 2, 0);
  engine.update(match, status, nullptr, 0, 0);
  engine.update(match, status, nullptr, 0, 17999);
  TEST_ASSERT_EQUAL_UINT16(50, engine.state().blue_tickets_remaining);
  engine.update(match, status, nullptr, 0, 18000);
  TEST_ASSERT_EQUAL_UINT16(49, engine.state().blue_tickets_remaining);
  TEST_ASSERT_EQUAL_UINT16(50, engine.state().red_tickets_remaining);
  engine.update(match, status, nullptr, 0, 50 * 18000);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Team::Red), static_cast<int>(engine.state().winner));
}

namespace {
ConquestRecord snapshots[2];
uint8_t saves = 0;
bool failedSave(const ConquestRecord&) { return false; }
bool saveFirst(const ConquestRecord& record) { snapshots[0] = record; ++saves; return true; }
bool saveSecond(const ConquestRecord& record) { snapshots[1] = record; ++saves; return true; }
constexpr auto savers = std::array<LocalRelay::Save, 2>{saveFirst, saveSecond};

ConquestRecord newConquest() {
  ConquestRecord record{};
  record.config.match_id = 123456;
  record.config.key[0] = 1;
  record.config.interval_ms = 100;
  return record;
}

uint32_t code(const ConquestConfig& config, Team team, uint8_t from, uint8_t to, uint8_t relay) {
  // Doble determinista de la HAL. El test verifica el contexto que pasan ambos nodos.
  return (config.match_id % 1000U) * 100000U + static_cast<uint8_t>(team) * 10000U +
         from * 1000U + to * 100U + relay;
}

void enter(LocalRelay& relay, const LocalNodeStatus& status, uint32_t now,
           uint32_t value, LocalRelay::Save save) {
  for (uint32_t place = 10000000; place != 0; place /= 10)
    relay.onKey('0' + (value / place) % 10, status, now, code, save);
  relay.onKey('#', status, now, code, save);
}

void openInput(LocalRelay& relay, const LocalNodeStatus& status, uint32_t now,
               LocalRelay::Save save) {
  relay.onKey('0', status, now, code, save);
  relay.onKey('2', status, now, code, save);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(LocalRelay::Page::EnterCode), static_cast<int>(relay.page()));
}

LocalNodeStatus capture(uint8_t node, Team team, uint32_t now) {
  TEST_ASSERT_TRUE(config::node::configureFieldIdentity(node, 2));
  GameLogic game;
  game.begin(now, {8000, 8000, 18000, 100});
  ButtonSnapshot inputs{};
  inputs.blue_pressed = inputs.blue_edge_pressed = team == Team::Blue;
  inputs.red_pressed = inputs.red_edge_pressed = team == Team::Red;
  game.update(now + 1, inputs, 100);
  inputs.blue_edge_pressed = inputs.red_edge_pressed = false;
  inputs.blue_held_ms = inputs.red_held_ms = 8000;
  game.update(now + 8001, inputs, 100);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(ControlState::SIGNALING_CAPTURE_COMPLETE),
                        static_cast<int>(game.localStatus().state));
  game.update(now + 10000, ButtonSnapshot{}, 100);
  TEST_ASSERT_TRUE(isOwnedState(game.localStatus().state));
  return game.localStatus();
}
}

void test_conquest_four_offline_exchanges_and_victory_for_both_teams() {
  for (const Team team : {Team::Blue, Team::Red}) {
    auto record = newConquest();
    LocalRelay nodes[2];
    LocalNodeStatus status[2]{capture(1, team, 0), capture(2, team, 0)};
    uint32_t now = 10000;
    for (uint8_t i = 0; i < 2; ++i) {
      auto& node = nodes[i];
      node.restore(record);
      TEST_ASSERT_EQUAL_UINT8(0, node.available(team));
      node.update(status[i], now, savers[i]);
      TEST_ASSERT_EQUAL_UINT8(1, node.available(team));
      TEST_ASSERT_FALSE(status[i].lora_ready);
    }
    for (uint8_t stage = 1; stage <= 4; ++stage) {
      now += 9000;
      // Un salto de reloj muy superior a 25 puntos debe parar exactamente en el umbral.
      nodes[0].update(status[0], now, saveFirst);
      TEST_ASSERT_EQUAL_UINT8(100 - stage * 25, nodes[0].team(team).points);
      TEST_ASSERT_EQUAL_UINT8(stage, nodes[0].required(team));
      TEST_ASSERT_EQUAL_INT(static_cast<int>(Team::None), static_cast<int>(nodes[0].winner()));
      const auto writes_at_gate = saves;
      nodes[0].update(status[0], now + 1, saveFirst);
      TEST_ASSERT_EQUAL_UINT8(writes_at_gate, saves);
      if (stage == 4) {
        TEST_ASSERT_EQUAL_UINT8(4, nodes[0].available(team));
        TEST_ASSERT_EQUAL_UINT8(25, nodes[1].team(team).points);
      }
      nodes[1].update(status[1], now, saveSecond);
      TEST_ASSERT_EQUAL_UINT8(100 - stage * 25, nodes[1].team(team).points);
      for (uint8_t i = 0; i < 2; ++i) {
        const uint8_t other = 1 - i;
        nodes[other].onKey('0', status[other], now, code, savers[other]);
        nodes[other].onKey('1', status[other], now, code, savers[other]);
        nodes[other].onKey('0' + stage, status[other], now, code, savers[other]);
        TEST_ASSERT_EQUAL_UINT8(stage, nodes[other].selectedRelay());
        const auto transferred = nodes[other].shownCode();
        nodes[other].onKey('*', status[other], now, code, savers[other]);
        openInput(nodes[i], status[i], now, savers[i]);
        enter(nodes[i], status[i], now, transferred, savers[i]);
        TEST_ASSERT_EQUAL_UINT8(stage, nodes[i].team(team).unlocked);
      }
    }
    for (const auto& node : nodes)
      TEST_ASSERT_EQUAL_INT(static_cast<int>(team), static_cast<int>(node.winner()));
  }
}

void test_conquest_rejects_other_contexts_and_limits_attempts() {
  const auto match = newConquest();
  LocalRelay local;
  local.restore(match);
  const auto owner = capture(1, Team::Blue, 0);
  local.update(owner, 10000, saveFirst);
  local.update(owner, 15000, saveFirst);
  openInput(local, owner, 15000, saveFirst);
  auto old = match.config;
  --old.match_id;
  for (const auto wrong : {code(match.config, Team::Red, 2, 1, 1),
                           code(match.config, Team::Blue, 1, 2, 1),
                           code(match.config, Team::Blue, 2, 1, 2),
                           code(old, Team::Blue, 2, 1, 1), 0U}) {
    enter(local, owner, 15000, wrong, saveFirst);
    TEST_ASSERT_EQUAL_UINT8(1, local.required(Team::Blue));
  }
  TEST_ASSERT_TRUE(local.cooldown(15001));
  const uint32_t correct = code(match.config, Team::Blue, 2, 1, 1);
  enter(local, owner, 15001, correct, saveFirst);
  TEST_ASSERT_EQUAL_UINT8(1, local.required(Team::Blue));
  enter(local, owner, 45000, correct, saveFirst);
  TEST_ASSERT_EQUAL_UINT8(0, local.required(Team::Blue));
}

void test_conquest_recapture_and_restart_preserve_independent_progress() {
  LocalRelay local;
  local.restore(newConquest());
  const auto blue = capture(1, Team::Blue, 0);
  const auto red = capture(1, Team::Red, 0);
  local.update(blue, 10000, saveFirst);
  local.update(blue, 12500, saveFirst);
  openInput(local, blue, 12500, saveFirst);
  enter(local, blue, 12500, code(local.config(), Team::Blue, 2, 1, 1), saveFirst);
  local.update(blue, 13000, saveFirst);
  TEST_ASSERT_EQUAL_UINT8(70, local.team(Team::Blue).points);
  local.update(LocalNodeStatus{}, 13500, saveFirst);
  local.update(red, 20000, saveFirst);
  local.update(red, 21000, saveFirst);
  TEST_ASSERT_EQUAL_UINT8(90, local.team(Team::Red).points);
  TEST_ASSERT_EQUAL_UINT8(70, local.team(Team::Blue).points);
  TEST_ASSERT_EQUAL_UINT8(1, local.team(Team::Blue).unlocked);
  TEST_ASSERT_TRUE(validConquestRecord(snapshots[0]));

  LocalRelay rebooted;
  rebooted.restore(snapshots[0]);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Team::Red), static_cast<int>(rebooted.owner()));
  TEST_ASSERT_EQUAL_UINT32(123456, rebooted.config().match_id);
  TEST_ASSERT_EQUAL_UINT8(2, rebooted.available(Team::Blue));
  rebooted.update(red, 400000, saveFirst);
  TEST_ASSERT_EQUAL_UINT8(90, rebooted.team(Team::Red).points);
  rebooted.update(LocalNodeStatus{}, 400010, saveFirst);
  rebooted.update(blue, 410000, saveFirst);
  TEST_ASSERT_EQUAL_UINT8(70, rebooted.team(Team::Blue).points);
  rebooted.update(blue, 410100, saveFirst);
  TEST_ASSERT_EQUAL_UINT8(69, rebooted.team(Team::Blue).points);
  rebooted.update(blue, 410200, failedSave);
  TEST_ASSERT_TRUE(rebooted.storageError());
  TEST_ASSERT_EQUAL_UINT8(69, rebooted.team(Team::Blue).points);
}
int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_provisioned_identity_rejects_reserved_and_out_of_match_ids);
  RUN_TEST(test_field_topology_scales_without_capturing_organizer);
  RUN_TEST(test_two_nodes_require_both_for_drain_and_freeze_on_link_loss);
  RUN_TEST(test_actual_wire_packets_recover_peer_and_ownership_in_both_directions);
  RUN_TEST(test_single_point_conquest_uses_local_node_two_and_drains_without_radio);
  RUN_TEST(test_conquest_four_offline_exchanges_and_victory_for_both_teams);
  RUN_TEST(test_conquest_rejects_other_contexts_and_limits_attempts);
  RUN_TEST(test_conquest_recapture_and_restart_preserve_independent_progress);
  return UNITY_END();
}
