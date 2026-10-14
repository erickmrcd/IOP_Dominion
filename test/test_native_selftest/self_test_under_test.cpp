// Compilar el SelfTest real solo en esta suite; no incluir HAL LCD/LoRa real.
#include "../../src/board/self_test.cpp"

namespace iop {
DisplayManager::DisplayManager() = default;
void DisplayManager::showSelfTestStep(const char*, const char*, const char*) {}
bool LoRaManager::available() const { return false; }
bool LoRaManager::pollReceive(StatePacket&) { return false; }
}  // namespace iop
