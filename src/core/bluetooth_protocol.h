#pragma once

#include <stddef.h>
#include "core/download_mission.h"
#include "core/runtime_settings.h"
#include "core/local_relay.h"

namespace iop {

enum class BluetoothOperation : uint8_t {
  Auth, Get, Set, Pause, Reset, Status, SelectArmy, OtaBegin, OtaWrite, OtaFinish, OtaAbort,
  ConquestStart, Unknown
};

struct BluetoothCommand {
  uint32_t id = 0;
  BluetoothOperation operation = BluetoothOperation::Unknown;
  uint16_t base_revision = 0;
  char pin[kAdminPinLength + 1]{};
  RuntimeSettings settings{};
  MissionArmy army = MissionArmy::USA;
  // Vistas del frame mutable, validas hasta la siguiente lectura.
  const char* profile = nullptr;
  const char* sha256 = nullptr;
  const char* signature = nullptr;
  const char* data = nullptr;
  uint32_t size = 0;
  uint32_t offset = 0;
  ConquestConfig conquest{};
};

struct BluetoothSnapshot {
  const char* ota_profile = nullptr;
  uint8_t node_id = 0;
  uint16_t revision = 0;
  bool persisted = false;
  bool radio_ready = false;
  bool locked = false;
  ControlState capture_state = ControlState::NEUTRAL_IDLE;
  const DownloadMission* mission = nullptr;
  uint32_t now_ms = 0;
  bool display_ready = false;
  GameModeType mode = GameModeType::DATA_DOWNLOAD;
  uint8_t input_stage = 0;
  const LocalRelay* conquest = nullptr;
  Team relay_owner = Team::None;
  const GlobalMatchState* territorial = nullptr;
};

const char* decodeBluetoothCommand(char* frame, const RuntimeSettings& current,
                                   BluetoothCommand& command);
size_t encodeBluetoothReply(char* output, size_t capacity, const BluetoothCommand& command,
                            const char* error, const RuntimeSettings* settings = nullptr,
                            const BluetoothSnapshot* snapshot = nullptr);
size_t encodeStoredSettings(const RuntimeSettings& settings, char* output, size_t capacity);
bool decodeStoredSettings(char* input, RuntimeSettings& settings);

}  // namespace iop
