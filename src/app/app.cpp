#include "app/app.h"

#include <Arduino.h>
#include <SPI.h>

namespace iop {

void App::begin() {
  Serial.begin(115200);

  power_manager_.begin();
  outputs_.begin();
  buzzer_.begin();
  buttons_.begin();

  SPI.begin();

  const uint32_t now_ms = millis();
  scheduler_.begin(now_ms);
  buttons_.update(now_ms);
  game_logic_.begin(now_ms);

  const bool display_ready = display_manager_.begin();
  const bool lora_ready = lora_manager_.begin();

  power_manager_.setDisplayReady(display_ready);
  power_manager_.setLoRaReady(lora_ready);
  game_logic_.setSubsystemHealth(display_ready, lora_ready, power_manager_.degradedMode());

  outputs_.apply(game_logic_.buildOutputFrame(), now_ms);
  buzzer_.setMode(game_logic_.buzzerMode());
  buzzer_.update(now_ms);
  display_manager_.update(game_logic_.localStatus(), game_logic_.remoteStatuses(),
                          game_logic_.remoteStatusCount(), now_ms, true);

  if (!lora_ready) {
    Serial.println(F("LoRa init failed"));
  }
}

void App::update() {
  const uint32_t now_ms = millis();

  if (lora_manager_.available()) {
    StatePacket packet{};
    while (lora_manager_.pollReceive(packet)) {
      game_logic_.applyIncomingPacket(packet, now_ms);
    }
  }

  const ScheduleFlags flags = scheduler_.update(now_ms);

  if (flags.input_tick) {
    buttons_.update(now_ms);
  }

  if (flags.logic_tick) {
    game_logic_.update(now_ms, buttons_.snapshot());
  }

  outputs_.apply(game_logic_.buildOutputFrame(), now_ms);
  buzzer_.setMode(game_logic_.buzzerMode());
  buzzer_.update(now_ms);

  if (display_manager_.available() && flags.display_tick) {
    display_manager_.update(game_logic_.localStatus(), game_logic_.remoteStatuses(),
                            game_logic_.remoteStatusCount(), now_ms);
  }

  if (lora_manager_.available() && (game_logic_.needsBroadcast() || flags.heartbeat_tick)) {
    const MessageType message_type =
        game_logic_.needsBroadcast() ? MessageType::STATE_SNAPSHOT : MessageType::HEARTBEAT;
    if (lora_manager_.sendState(game_logic_.localStatus(), message_type, now_ms) &&
        message_type == MessageType::STATE_SNAPSHOT) {
      game_logic_.markBroadcastSent();
    }
  }
}

}  // namespace iop
