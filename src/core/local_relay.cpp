#include "core/local_relay.h"

#include <algorithm>

namespace iop {
namespace {
constexpr uint8_t kStep = kConquestPoints / kConquestRelays;
static_assert(kConquestPoints % kConquestRelays == 0);

uint8_t index(Team team) { return team == Team::Red ? 1 : 0; }

uint8_t floorFor(uint8_t unlocked) {
  return unlocked >= kConquestRelays - 1 ? 0 : kConquestPoints - kStep * (unlocked + 1U);
}

uint8_t peer(uint8_t node) { return node == 1 ? 2 : 1; }
}

bool validConquestConfig(const ConquestConfig& config) {
  return config.match_id != 0 && config.interval_ms >= 100 &&
         config.interval_ms <= 86400000UL &&
         std::any_of(config.key, config.key + kConquestKeyBytes, [](uint8_t byte) { return byte != 0; });
}

bool validConquestRecord(const ConquestRecord& record) {
  if (!validConquestConfig(record.config)) return false;
  if (record.owner > Team::Red ||
      (record.owner != Team::None && !record.teams[index(record.owner)].captured)) return false;
  uint8_t winners = 0;
  for (const auto& team : record.teams) {
    if (team.points > kConquestPoints || team.unlocked > kConquestRelays || team.captured > 1 ||
        team.points < floorFor(team.unlocked)) return false;
    if (!team.captured && (team.points != kConquestPoints || team.unlocked != 0)) return false;
    if (team.unlocked > 0) {
      const auto threshold = kConquestPoints - kStep * team.unlocked;
      if (team.points > threshold) return false;
    }
    winners += team.unlocked == kConquestRelays;
  }
  return winners == 0 || (winners == 1 && record.owner != Team::None &&
                         record.teams[index(record.owner)].unlocked == kConquestRelays);
}

void LocalRelay::restore(const ConquestRecord& record) {
  *this = LocalRelay{};
  if (validConquestRecord(record)) record_ = record;
}

const TeamConquest& LocalRelay::team(const Team team) const { return record_.teams[index(team)]; }

Team LocalRelay::winner() const {
  if (team(Team::Blue).unlocked == kConquestRelays) return Team::Blue;
  if (team(Team::Red).unlocked == kConquestRelays) return Team::Red;
  return Team::None;
}

uint8_t LocalRelay::required(const Team owner) const {
  if (owner == Team::None) return 0;
  const auto& state = team(owner);
  return state.unlocked < kConquestRelays && state.points == floorFor(state.unlocked)
      ? state.unlocked + 1U : 0;
}

uint8_t LocalRelay::available(const Team owner) const {
  if (owner == Team::None || !team(owner).captured) return 0;
  const auto points = team(owner).points;
  if (points == 0) return kConquestRelays;
  // El ultimo codigo se reserva para completar el punto a cero.
  return std::min<int>(kConquestRelays - 1, 1 + (kConquestPoints - points) / kStep);
}

bool LocalRelay::commit(const ConquestRecord& candidate, const Save save) {
  if (!save(candidate)) {
    storage_error_ = true;
    return false;
  }
  record_ = candidate;
  return true;
}

void LocalRelay::feedback(const Signal signal, const uint32_t now_ms) {
  signal_ = signal;
  signal_since_ = now_ms;
}

LocalRelay::Signal LocalRelay::signal(const uint32_t now_ms) const {
  return now_ms - signal_since_ < 2600 ? signal_ : Signal::None;
}

bool LocalRelay::cooldown(const uint32_t now_ms) const {
  return strikes_ >= 5 && now_ms - cooldown_since_ < 30000;
}

void LocalRelay::update(const LocalNodeStatus& status, const uint32_t now_ms, const Save save) {
  const Team owner = isOwnedState(status.state) ? status.owner : Team::None;
  if (editor_team_ != owner) {
    editor_team_ = owner;
    page_ = Page::Point;
    entry_ = digits_ = selected_ = 0;
  }
  if (!ready() || storage_error_ || winner() != Team::None) return;
  if (record_.owner != status.owner) {
    auto next = record_;
    next.owner = status.owner;
    if (status.owner != Team::None) next.teams[index(status.owner)].captured = 1;
    if (!commit(next, save)) return;
  }
  if (owner == Team::None) {
    timer_team_ = Team::None;
    return;
  }
  if (timer_team_ != owner || required(owner)) {
    timer_team_ = owner;
    last_tick_ = now_ms;
  }
  auto next = record_;
  auto& state = next.teams[index(owner)];
  const uint32_t ticks = (now_ms - last_tick_) / next.config.interval_ms;
  const uint8_t spend = std::min<uint32_t>(ticks, state.points - floorFor(state.unlocked));
  if (spend == 0) return;
  state.points -= spend;
  if (!commit(next, save)) return;
  last_tick_ += spend * next.config.interval_ms;
  if (spend != 0 && state.points == 0) feedback(Signal::Complete, now_ms);
}

void LocalRelay::onKey(const char key, const LocalNodeStatus& status, const uint32_t now_ms,
                      const Code code, const Save save) {
  const auto owner = status.owner;
  if (!ready() || storage_error_ || !isOwnedState(status.state) ||
      owner == Team::None || owner != editor_team_ || !team(owner).captured) return;
  if (page_ == Page::Point) {
    if (key == '0') page_ = Page::Menu;
    return;
  }
  if (key == '*') {
    if (digits_ != 0) entry_ = digits_ = 0;
    else page_ = Page::Point;
    return;
  }
  if (page_ == Page::Menu) {
    if (key == '1') page_ = Page::ShowCode;
    if (key == '2' && winner() == Team::None && required(owner) && !cooldown(now_ms))
      page_ = Page::EnterCode;
    selected_ = 0;
    return;
  }
  if (page_ == Page::ShowCode) {
    if (key >= '1' && key <= '0' + available(owner)) {
      selected_ = key - '0';
      shown_code_ = code(record_.config, owner, status.node_id, peer(status.node_id), selected_);
    }
    return;
  }
  if (cooldown(now_ms)) return;
  if (key >= '0' && key <= '9' && digits_ < kConquestCodeDigits) {
    entry_ = 10U * entry_ + (key - '0');
    ++digits_;
  }
  if (key != '#' || digits_ != kConquestCodeDigits) return;
  const uint8_t relay = required(owner);
  const uint32_t candidate = entry_;
  entry_ = digits_ = 0;
  if (strikes_ >= 5) strikes_ = 0;
  if (!relay || candidate != code(record_.config, owner, peer(status.node_id), status.node_id, relay)) {
    if (++strikes_ == 5) cooldown_since_ = now_ms;
    feedback(Signal::Wrong, now_ms);
    return;
  }
  auto next = record_;
  next.teams[index(owner)].unlocked = relay;
  if (!commit(next, save)) return;
  strikes_ = 0;
  last_tick_ = now_ms;
  page_ = Page::Point;
  feedback(relay == kConquestRelays ? Signal::Victory : Signal::Unlocked, now_ms);
}

}  // namespace iop
