#include "hal/settings_storage.h"

#include <Preferences.h>
#include "core/bluetooth_protocol.h"

namespace iop {

bool SettingsStorage::load(RuntimeSettings& settings) {
  Preferences preferences;
  if (!preferences.begin("iop-settings", true)) return false;
  const size_t length = preferences.getBytesLength("config");
  bool loaded = false;
  if (length > 0 && length < sizeof(buffer_) &&
      preferences.getBytes("config", buffer_, length) == length) {
    buffer_[length] = '\0';
    loaded = decodeStoredSettings(buffer_, settings);
  }
  preferences.end();
  return loaded;
}

bool SettingsStorage::save(const RuntimeSettings& settings) {
  const size_t length = encodeStoredSettings(settings, buffer_, sizeof(buffer_));
  if (length == 0) return false;
  Preferences preferences;
  if (!preferences.begin("iop-settings", false)) return false;
  const bool saved = preferences.putBytes("config", buffer_, length) == length;
  preferences.end();
  return saved;
}

}  // namespace iop
