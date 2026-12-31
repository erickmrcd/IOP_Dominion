#pragma once

#include <stddef.h>
#include <stdint.h>

namespace iop::config::bluetooth {

constexpr char kDeviceNamePrefix[] = "IOP-Dominion";
// Codigo inicial de administracion. Cambiarlo desde la app antes del evento.
constexpr char kDefaultAdminPin[] = "246810";
constexpr uint8_t kProtocolVersion = 1;
constexpr size_t kMaxFrameBytes = 4096;
constexpr size_t kReadBudgetBytes = 256;
constexpr size_t kWriteChunkBytes = 128;
constexpr unsigned long kFrameTimeoutMs = 5000;

}  // namespace iop::config::bluetooth
