#include "hal/field_diagnostics.h"

#include <Arduino.h>
#include "config/feature_flags.h"

namespace iop {

void FieldDiagnostics::identityRequired() {
  if (config::flags::kEnableSerialLog) Serial.println("[FIELD] ERROR IDENTITY_REQUIRED");
}

void FieldDiagnostics::write(const FieldDiagnosticFrame& f) {
  if (!config::flags::kEnableSerialLog) return;
  Serial.printf("[FIELD] {\"node\":%u,\"peer\":%u,\"mode\":%u,\"nodes\":%u,"
                "\"revision\":%u,\"radio\":%u,\"tx\":%lu,\"tx_fail\":%lu,"
                "\"rx\":%lu,\"rejected\":%lu,\"seen\":%u,\"health\":\"%s\","
                "\"age\":%lu,\"rssi\":%d,\"snr\":%.1f,\"owner\":\"%s\","
                "\"blue_tickets\":%u,\"red_tickets\":%u}\n",
                f.node, f.peer, f.mode, f.points, f.revision, f.radio_ready,
                static_cast<unsigned long>(f.tx), static_cast<unsigned long>(f.tx_failed),
                static_cast<unsigned long>(f.rx), static_cast<unsigned long>(f.rejected), f.seen,
                f.health, static_cast<unsigned long>(f.age_ms), f.rssi, static_cast<double>(f.snr),
                f.owner, f.blue_tickets, f.red_tickets);
}

}  // namespace iop
