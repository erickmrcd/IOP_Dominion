// Real App and SelfTest, with LCD/radio/board stubs only in this native suite.
#include "../../src/app/app.cpp"
#include "../../src/board/self_test.cpp"

namespace iop {
BoardBringupResult BoardInit::begin(Buttons& buttons, KeypadManager& keypad, Outputs& outputs,
    Buzzer& buzzer, SpiBus& spi, DisplayManager&, LoRaManager&) {
  buttons.begin(); keypad.begin(); outputs.begin(); buzzer.begin(); spi.begin();
  BoardBringupResult result;
  result.spi_ready = true; result.display_ready = true; result.lora_ready = true;
  return result;
}
DisplayManager::DisplayManager() = default;
bool DisplayManager::available() const { return true; }
void DisplayManager::showBootBanner(const char*, const char*, const char*) {}
void DisplayManager::showSelfTestStep(const char*, const char*, const char*) {}
void DisplayManager::showModeSelector(const MatchConfig&, const ModeSelectorState&) {}
void DisplayManager::update(const LocalNodeStatus&, const NetworkHealthSummary&, const MatchConfig&,
    const GlobalMatchState&, const RemoteNodeStatus*, size_t, uint32_t, bool) {}
bool LoRaManager::available() const { return true; }
bool LoRaManager::pollReceive(StatePacket&) { return false; }
bool LoRaManager::sendPacket(const StatePacket&) { return true; }
}  // namespace iop
