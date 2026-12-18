#include <unity.h>

#include "config/node_config.h"
#include "core/distributed_state.h"
#include "core/game_mode_engine.h"
#include "core/runtime_settings.h"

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

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_provisioned_identity_rejects_reserved_and_out_of_match_ids);
  RUN_TEST(test_field_topology_scales_without_capturing_organizer);
  RUN_TEST(test_two_nodes_require_both_for_drain_and_freeze_on_link_loss);
  RUN_TEST(test_actual_wire_packets_recover_peer_and_ownership_in_both_directions);
  return UNITY_END();
}
