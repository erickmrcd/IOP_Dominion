#pragma once

#include "core/types.h"

namespace iop {

constexpr uint8_t kConquestRelays = 4;
constexpr uint8_t kConquestPoints = 100;
constexpr uint8_t kConquestCodeDigits = 8;
constexpr uint8_t kConquestKeyBytes = 32;

struct ConquestConfig {
  uint32_t match_id = 0;
  uint32_t interval_ms = 0;
  uint8_t key[kConquestKeyBytes]{};
};

struct TeamConquest {
  uint8_t points = kConquestPoints;
  uint8_t unlocked = 0;
  uint8_t captured = 0;
};

struct ConquestRecord {
  ConquestConfig config;
  TeamConquest teams[2];
  Team owner = Team::None;
};

bool validConquestConfig(const ConquestConfig& config);
bool validConquestRecord(const ConquestRecord& record);

class LocalRelay {
 public:
  using Code = uint32_t (*)(const ConquestConfig&, Team, uint8_t source,
                            uint8_t destination, uint8_t relay);
  using Save = bool (*)(const ConquestRecord&);
  enum class Page : uint8_t { Point, Menu, ShowCode, EnterCode };
  enum class Signal : uint8_t { None, Wrong, Unlocked, Complete, Victory };

  void restore(const ConquestRecord& record);
  const ConquestConfig& config() const { return record_.config; }
  bool ready() const { return record_.config.match_id != 0; }
  Team owner() const { return record_.owner; }
  bool storageError() const { return storage_error_; }
  const TeamConquest& team(Team team) const;
  Team winner() const;
  uint8_t required(Team team) const;
  uint8_t available(Team team) const;
  void update(const LocalNodeStatus& status, uint32_t now_ms, Save save);
  void onKey(char key, const LocalNodeStatus& status, uint32_t now_ms, Code code, Save save);
  Page page() const { return page_; }
  bool editing() const { return page_ != Page::Point; }
  uint8_t digits() const { return digits_; }
  uint32_t entry() const { return entry_; }
  uint8_t selectedRelay() const { return selected_; }
  uint32_t shownCode() const { return shown_code_; }
  Signal signal(uint32_t now_ms) const;
  uint32_t signalAge(uint32_t now_ms) const { return now_ms - signal_since_; }
  bool cooldown(uint32_t now_ms) const;

 private:
  bool commit(const ConquestRecord& candidate, Save save);
  void feedback(Signal signal, uint32_t now_ms);
  ConquestRecord record_{};
  Team timer_team_ = Team::None;
  Team editor_team_ = Team::None;
  Page page_ = Page::Point;
  Signal signal_ = Signal::None;
  bool storage_error_ = false;
  uint8_t digits_ = 0, selected_ = 0, strikes_ = 0;
  uint32_t entry_ = 0, shown_code_ = 0, last_tick_ = 0, signal_since_ = 0, cooldown_since_ = 0;
};

}  // namespace iop
