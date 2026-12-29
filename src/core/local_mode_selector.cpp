#include "core/local_mode_selector.h"

#include "config/feature_flags.h"
#include "config/node_config.h"

namespace iop {

void LocalModeSelector::begin(const bool enabled) {
  enabled_ = enabled;
  confirm_pending_ = false;
  state_ = ModeSelectorState{};
}

void LocalModeSelector::open(const MatchConfig& current_config, const uint32_t now_ms) {
  if (!enabled_ || current_config.local_node_role == NodeRole::Organizer ||
      current_config.organizer_present) {
    return;
  }

  working_config_ = current_config;
  confirm_pending_ = false;
  state_ = ModeSelectorState{};
  state_.active = true;
  state_.field = ModeSelectionField::GameMode;
  state_.activated_ms = now_ms;
  state_.last_input_ms = now_ms;
}

bool LocalModeSelector::update(const uint32_t now_ms, const ButtonSnapshot& buttons) {
  if (!state_.active) {
    return false;
  }

  bool changed = false;

  switch (state_.field) {
    case ModeSelectionField::GameMode:
      if (buttons.blue_edge_pressed) {
        cycleMode();
        state_.dirty = true;
        changed = true;
      }
      if (buttons.red_edge_pressed) {
        moveToField(working_config_.game_mode == GameModeType::DATA_DOWNLOAD ||
                            working_config_.game_mode == GameModeType::LOCAL_RELAY
                        ? ModeSelectionField::LocalNodeId : ModeSelectionField::ActiveNodeCount,
                    now_ms);
        changed = true;
      }
      break;

    case ModeSelectionField::ActiveNodeCount:
      if (buttons.blue_edge_pressed) {
        cycleActiveNodeCount();
        state_.dirty = true;
        changed = true;
      }
      if (buttons.red_edge_pressed) {
        moveToField(ModeSelectionField::LocalNodeId, now_ms);
        changed = true;
      }
      break;

    case ModeSelectionField::LocalNodeId:
      if (buttons.red_edge_pressed) {
        moveToField(ModeSelectionField::Confirm, now_ms);
        changed = true;
      }
      break;

    case ModeSelectionField::Confirm:
      if (buttons.blue_edge_pressed) {
        bumpMatchConfigRevision(working_config_);
        state_.confirmed = true;
        state_.active = false;
        confirm_pending_ = true;
        changed = true;
      } else if (buttons.red_edge_pressed) {
        state_.active = false;
        state_.confirmed = false;
        changed = true;
      }
      break;
  }

  if (changed) {
    state_.last_input_ms = now_ms;
  }

  return changed;
}

bool LocalModeSelector::active() const {
  return state_.active;
}

const MatchConfig& LocalModeSelector::workingConfig() const {
  return working_config_;
}

const ModeSelectorState& LocalModeSelector::state() const {
  return state_;
}

bool LocalModeSelector::consumeConfirmedConfig(MatchConfig& out_config) {
  if (!confirm_pending_) {
    return false;
  }

  confirm_pending_ = false;
  out_config = working_config_;
  return true;
}

void LocalModeSelector::cycleMode() {
  GameModeType next_mode = working_config_.game_mode;

  do {
    switch (next_mode) {
      case GameModeType::Unknown:
      case GameModeType::ESCALATION:
        next_mode = GameModeType::CONQUEST_SUPERIORITY;
        break;
      case GameModeType::CONQUEST_SUPERIORITY:
        next_mode = GameModeType::KING_OF_THE_HILL;
        break;
      case GameModeType::KING_OF_THE_HILL:
        next_mode = GameModeType::RUSH_OR_SECTOR;
        break;
      case GameModeType::RUSH_OR_SECTOR:
        next_mode = GameModeType::DATA_DOWNLOAD;
        break;
      case GameModeType::DATA_DOWNLOAD:
        if (working_config_.local_node_id >= 1 && working_config_.local_node_id <= 2 &&
            working_config_.local_node_role == NodeRole::Point) {
          next_mode = GameModeType::LOCAL_RELAY;
          break;
        }
        next_mode = GameModeType::ESCALATION;
        break;
      case GameModeType::LOCAL_RELAY:
      default:
        next_mode = GameModeType::ESCALATION;
        break;
    }
  } while (next_mode == GameModeType::CONQUEST_SUPERIORITY &&
           !config::flags::kEnableConquestSuperiorityMode);

  setGameMode(working_config_, next_mode);
  if (next_mode == GameModeType::LOCAL_RELAY) setActiveNodeCount(working_config_, 2);
}

void LocalModeSelector::cycleActiveNodeCount() {
  uint8_t next_count = static_cast<uint8_t>(working_config_.active_node_count + 1U);
  if (next_count > config::node::maxActiveNodes()) {
    next_count = 1U;
  }

  setActiveNodeCount(working_config_, next_count);
}

void LocalModeSelector::moveToField(const ModeSelectionField field, const uint32_t now_ms) {
  state_.field = field;
  state_.last_input_ms = now_ms;
}

}  // namespace iop
