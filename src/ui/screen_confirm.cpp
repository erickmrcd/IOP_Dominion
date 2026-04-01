#include "ui/screen_confirm.h"

#include <stdio.h>

namespace iop {

void renderConfirmScreen(UiFrame& frame, const UiDataModel& data_model,
                         const UiNavigationState& navigation_state) {
  snprintf(frame.title, sizeof(frame.title), "Confirm Action");
  snprintf(frame.subtitle, sizeof(frame.subtitle), "Organizer control placeholder");

  frame.metric_count = 2;
  snprintf(frame.metrics[0].label, sizeof(frame.metrics[0].label), "Message");
  snprintf(frame.metrics[0].value, sizeof(frame.metrics[0].value), "%s",
           messageTypeShortName(navigation_state.pending_message_type));
  snprintf(frame.metrics[1].label, sizeof(frame.metrics[1].label), "Sync");
  snprintf(frame.metrics[1].value, sizeof(frame.metrics[1].value), "%s",
           data_model.control_session != nullptr
               ? syncStateShortName(data_model.control_session->sync_state)
               : "UNK");

  frame.row_count = 2;
  snprintf(frame.rows[0].primary, sizeof(frame.rows[0].primary), "Apply locally and queue");
  snprintf(frame.rows[0].secondary, sizeof(frame.rows[0].secondary), "UI -> session -> control message");
  frame.rows[0].selected = (navigation_state.selected_index == 0U);
  snprintf(frame.rows[1].primary, sizeof(frame.rows[1].primary), "Cancel");
  snprintf(frame.rows[1].secondary, sizeof(frame.rows[1].secondary), "Observer mode remains available");
  frame.rows[1].selected = (navigation_state.selected_index == 1U);

  frame.action_count = 2;
  frame.actions[0].action = UiNavigationAction::Confirm;
  snprintf(frame.actions[0].label, sizeof(frame.actions[0].label), "Confirm");
  frame.actions[1].action = UiNavigationAction::Cancel;
  snprintf(frame.actions[1].label, sizeof(frame.actions[1].label), "Cancel");

  snprintf(frame.footer, sizeof(frame.footer), "Placeholder transport, protocol already modeled");
}

}  // namespace iop
