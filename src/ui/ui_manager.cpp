#include "ui/ui_manager.h"

#include <string.h>

#include "config/app_config.h"
#include "ui/screen_confirm.h"
#include "ui/screen_dashboard.h"
#include "ui/screen_global_status.h"
#include "ui/screen_match_config.h"
#include "ui/screen_mode_select.h"
#include "ui/screen_node_monitor.h"

namespace iop {

void UiManager::begin() {
  navigation_ = UiNavigationState{};
  frame_ = UiFrame{};
  selectable_rows_ = 0;
  last_render_ms_ = 0;
}

bool UiManager::handleAction(const UiNavigationAction action, const uint32_t now_ms) {
  (void)now_ms;

  switch (action) {
    case UiNavigationAction::OpenDashboard:
      setScreen(UiScreenId::Dashboard);
      return true;
    case UiNavigationAction::OpenModeSelect:
      setScreen(UiScreenId::ModeSelect);
      return true;
    case UiNavigationAction::OpenMatchConfig:
      setScreen(UiScreenId::MatchConfig);
      return true;
    case UiNavigationAction::OpenNodeMonitor:
      setScreen(UiScreenId::NodeMonitor);
      return true;
    case UiNavigationAction::OpenGlobalStatus:
      setScreen(UiScreenId::GlobalStatus);
      return true;
    case UiNavigationAction::OpenConfirm:
      setScreen(UiScreenId::Confirm);
      navigation_.confirm_context_pending = true;
      return true;
    case UiNavigationAction::QueueConfigPush:
      navigation_.pending_message_type = MessageType::CONFIG_PUSH;
      navigation_.confirm_context_pending = true;
      setScreen(UiScreenId::Confirm);
      return true;
    case UiNavigationAction::QueueMatchStart:
      navigation_.pending_message_type = MessageType::MATCH_START;
      navigation_.confirm_context_pending = true;
      setScreen(UiScreenId::Confirm);
      return true;
    case UiNavigationAction::QueueMatchStop:
      navigation_.pending_message_type = MessageType::MATCH_STOP;
      navigation_.confirm_context_pending = true;
      setScreen(UiScreenId::Confirm);
      return true;
    case UiNavigationAction::QueueMatchReset:
      navigation_.pending_message_type = MessageType::MATCH_RESET;
      navigation_.confirm_context_pending = true;
      setScreen(UiScreenId::Confirm);
      return true;
    case UiNavigationAction::NextItem:
      if (selectable_rows_ == 0U) {
        return false;
      }
      navigation_.selected_index =
          static_cast<uint8_t>((navigation_.selected_index + 1U) % selectable_rows_);
      return true;
    case UiNavigationAction::PreviousItem:
      if (selectable_rows_ == 0U) {
        return false;
      }
      navigation_.selected_index = (navigation_.selected_index == 0U)
                                       ? static_cast<uint8_t>(selectable_rows_ - 1U)
                                       : static_cast<uint8_t>(navigation_.selected_index - 1U);
      return true;
    case UiNavigationAction::Back:
      setScreen(UiScreenId::Dashboard);
      navigation_.confirm_context_pending = false;
      return true;
    case UiNavigationAction::Cancel:
      if (navigation_.current_screen == UiScreenId::Confirm) {
        navigation_.confirm_context_pending = false;
        setScreen(UiScreenId::Dashboard);
        return true;
      }
      return false;
    case UiNavigationAction::Confirm:
      navigation_.confirm_context_pending = false;
      return true;
    case UiNavigationAction::None:
    case UiNavigationAction::Increment:
    case UiNavigationAction::Decrement:
    case UiNavigationAction::ToggleOption:
    case UiNavigationAction::Select:
      return false;
  }

  return false;
}

bool UiManager::update(const UiDataModel& data_model, const uint32_t now_ms) {
  UiFrame next_frame{};
  next_frame.screen_id = navigation_.current_screen;

  switch (navigation_.current_screen) {
    case UiScreenId::Dashboard:
      renderDashboardScreen(next_frame, data_model, navigation_);
      break;
    case UiScreenId::ModeSelect:
      renderModeSelectScreen(next_frame, data_model, navigation_);
      break;
    case UiScreenId::MatchConfig:
      renderMatchConfigScreen(next_frame, data_model, navigation_);
      break;
    case UiScreenId::NodeMonitor:
      renderNodeMonitorScreen(next_frame, data_model, navigation_);
      break;
    case UiScreenId::GlobalStatus:
      renderGlobalStatusScreen(next_frame, data_model, navigation_);
      break;
    case UiScreenId::Confirm:
      renderConfirmScreen(next_frame, data_model, navigation_);
      break;
  }

  selectable_rows_ = next_frame.row_count;
  if (selectable_rows_ == 0U) {
    navigation_.selected_index = 0U;
  } else if (navigation_.selected_index >= selectable_rows_) {
    navigation_.selected_index = static_cast<uint8_t>(selectable_rows_ - 1U);
  }

  if (memcmp(&frame_, &next_frame, sizeof(frame_)) == 0) {
    return false;
  }

  frame_ = next_frame;
  last_render_ms_ = now_ms;
  return true;
}

const UiFrame& UiManager::frame() const {
  return frame_;
}

const UiNavigationState& UiManager::state() const {
  return navigation_;
}

void UiManager::setScreen(const UiScreenId screen_id) {
  navigation_.current_screen = screen_id;
  navigation_.selected_index = 0;
}

}  // namespace iop
