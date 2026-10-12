#pragma once

#include "core/line_framer.h"

namespace iop {

class BluetoothManager {
 public:
  bool begin(uint8_t node_id);
  void update(uint32_t now_ms);
  bool connected() const { return connected_; }
  uint32_t session() const;
  bool canRespond() const { return connected_ && tx_length_ == 0; }
  bool readFrame(uint32_t now_ms);
  char* frame() { return rx_.data(); }
  bool frameOverflowed() const { return rx_.overflowed(); }
  char* responseBuffer() { return tx_; }
  void sendResponse(size_t length);
 private:
  LineFramer rx_;
  char tx_[config::bluetooth::kMaxFrameBytes + 2]{};
  size_t tx_length_ = 0;
  size_t tx_offset_ = 0;
  uint32_t session_ = 0;
  bool ready_ = false;
  bool connected_ = false;
  bool frame_consumed_ = false;
};

}  // namespace iop
