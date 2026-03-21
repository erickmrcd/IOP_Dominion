#include "ui/screen_main.h"

#include <stdio.h>

#include "config/node_config.h"

namespace iop {

void renderMainScreen(U8X8& display, const LocalNodeStatus& status) {
  char line0[17] = {0};
  char line1[17] = {0};
  char line2[17] = {0};

  snprintf(line0, sizeof(line0), "N%u %.5s %-4s", status.node_id, config::node::visibleName(),
           controlStateShortName(status.state));
  snprintf(line1, sizeof(line1), "OWN:%s ACT:%s", teamShortName(status.owner),
           teamShortName(status.active_team));
  snprintf(line2, sizeof(line2), "TOK:%03u D:%u L:%u", status.token_count,
           status.display_ready ? 1 : 0, status.lora_ready ? 1 : 0);

  display.drawString(0, 0, "                ");
  display.drawString(0, 1, "                ");
  display.drawString(0, 2, "                ");
  display.drawString(0, 0, line0);
  display.drawString(0, 1, line1);
  display.drawString(0, 2, line2);
}

}  // namespace iop
