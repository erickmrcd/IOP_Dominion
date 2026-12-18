#pragma once

#include <stdint.h>

namespace iop {

struct FieldDiagnosticFrame {
  uint8_t node, peer, mode, points;
  uint16_t revision;
  bool radio_ready, seen;
  uint32_t tx, tx_failed, rx, rejected, age_ms;
  int16_t rssi;
  float snr;
  const char* health;
  const char* owner;
  uint16_t blue_tickets, red_tickets;
};

class FieldDiagnostics {
 public:
  static void identityRequired();
  static void write(const FieldDiagnosticFrame& frame);
};

}  // namespace iop
