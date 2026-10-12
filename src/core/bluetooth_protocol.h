#pragma once

#include <stddef.h>
#include "core/download_mission.h"
#include "core/runtime_settings.h"

namespace iop {

enum class BluetoothOperation : uint8_t { Auth, Get, Set, Pause, Reset, Unknown };

struct BluetoothCommand {
  uint32_t id = 0;
  BluetoothOperation operation = BluetoothOperation::Unknown;
  uint16_t base_revision = 0;
  char pin[kAdminPinLength + 1]{};
  RuntimeSettings settings{};
};

struct BluetoothSnapshot {
  uint8_t node_id = 0;
  uint16_t revision = 0;
  bool persisted = false;
  bool radio_ready = false;
  bool locked = false;
  ControlState capture_state = ControlState::NEUTRAL_IDLE;
  const DownloadMission* mission = nullptr;
};

const char* decodeBluetoothCommand(char* frame, const RuntimeSettings& current,
                                   BluetoothCommand& command);
size_t encodeBluetoothReply(char* output, size_t capacity, const BluetoothCommand& command,
                            const char* error, const RuntimeSettings* settings = nullptr,
                            const BluetoothSnapshot* snapshot = nullptr);
size_t encodeStoredSettings(const RuntimeSettings& settings, char* output, size_t capacity);
bool decodeStoredSettings(char* input, RuntimeSettings& settings);

}  // namespace iop
