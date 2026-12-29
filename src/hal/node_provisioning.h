#pragma once

namespace iop {

// Lee solo la identidad de instalacion; separado de ajustes de juego/Bluetooth.
class NodeProvisioning {
 public:
  static bool load();
};

}  // namespace iop
