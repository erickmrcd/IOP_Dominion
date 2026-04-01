#pragma once

#include <stddef.h>
#include <stdint.h>

#include "core/protocol.h"
#include "core/types.h"

namespace iop {

struct UiMetric {
  char label[18]{};
  char value[24]{};
};

struct UiRow {
  char primary[40]{};
  char secondary[56]{};
  bool selected = false;
  bool attention = false;
};

struct UiActionButton {
  UiNavigationAction action = UiNavigationAction::None;
  char label[16]{};
  bool enabled = true;
};

struct UiFrame {
  UiScreenId screen_id = UiScreenId::Dashboard;
  char title[32]{};
  char subtitle[48]{};
  char footer[64]{};
  uint8_t metric_count = 0;
  UiMetric metrics[constants::kMaxUiMetrics]{};
  uint8_t row_count = 0;
  UiRow rows[constants::kMaxUiRows]{};
  uint8_t action_count = 0;
  UiActionButton actions[constants::kMaxUiActions]{};
};

struct UiNavigationState {
  UiScreenId current_screen = UiScreenId::Dashboard;
  uint8_t selected_index = 0;
  bool confirm_context_pending = false;
  MessageType pending_message_type = MessageType::CONFIG_PUSH;
};

struct UiDataModel {
  const ControlSessionSnapshot* control_session = nullptr;
  const NodeRegistryEntry* registry_entries = nullptr;
  size_t registry_count = 0;
  const NodeRegistrySummary* registry_summary = nullptr;
  const GlobalMatchState* global_state = nullptr;
  const NetworkHealthSummary* network_summary = nullptr;
  const LocalNodeStatus* local_status = nullptr;
};

class UiManager {
 public:
  void begin();
  bool handleAction(UiNavigationAction action, uint32_t now_ms);
  bool update(const UiDataModel& data_model, uint32_t now_ms);

  const UiFrame& frame() const;
  const UiNavigationState& state() const;

 private:
  void setScreen(UiScreenId screen_id);

  UiNavigationState navigation_{};
  UiFrame frame_{};
  uint8_t selectable_rows_ = 0;
  uint32_t last_render_ms_ = 0;
};

}  // namespace iop
