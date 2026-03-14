#pragma once

#include <stdint.h>

namespace iop {

class PowerManager {
 public:
  void begin();
  void setDisplayReady(bool ready);
  void setLoRaReady(bool ready);

  bool displayReady() const;
  bool loraReady() const;
  bool degradedMode() const;

 private:
  void writeSafeOff(uint8_t pin) const;

  bool display_ready_ = false;
  bool lora_ready_ = false;
};

}  // namespace iop
