#include "app/app.h"

#include <Arduino.h>

#include "config/game_config.h"

namespace iop {

void App::begin() {
  Serial.begin(115200);

  buttons_.begin();
  outputs_.begin();
  buzzer_.begin();
  display_manager_.begin();

  const uint32_t now_ms = millis();
  game_logic_.begin(now_ms);
  lora_ready_ = lora_manager_.begin();
  last_heartbeat_ms_ = now_ms;

  if (!lora_ready_) {
    Serial.println(F("LoRa init failed"));
  }

  display_manager_.update(game_logic_.localStatus(), game_logic_.remoteStatuses(),
                          game_logic_.remoteStatusCount(), now_ms);
}

void App::update() {
  const uint32_t now_ms = millis();

  buttons_.update(now_ms);

  if (lora_ready_) {
    LoRaPacket packet{};
    while (lora_manager_.pollReceive(packet)) {
      game_logic_.applyIncomingPacket(packet, now_ms);
    }
  }

  game_logic_.update(now_ms, buttons_.snapshot());

  outputs_.apply(game_logic_.buildOutputFrame(), now_ms);
  buzzer_.setMode(game_logic_.buzzerMode(now_ms));
  buzzer_.update(now_ms);
  display_manager_.update(game_logic_.localStatus(), game_logic_.remoteStatuses(),
                          game_logic_.remoteStatusCount(), now_ms);

  if (lora_ready_) {
    const bool state_changed = game_logic_.consumeBroadcastFlag();
    const bool heartbeat_due =
        (now_ms - last_heartbeat_ms_) >= config::game::kHeartbeatIntervalMs;

    if (state_changed || heartbeat_due) {
      const MessageType type =
          state_changed ? MessageType::STATE_SNAPSHOT : MessageType::HEARTBEAT;
      if (lora_manager_.sendState(game_logic_.localStatus(), type, now_ms)) {
        last_heartbeat_ms_ = now_ms;
      }
    }
  }
}

}  // namespace iop
