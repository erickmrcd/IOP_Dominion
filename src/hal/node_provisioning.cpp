#include "hal/node_provisioning.h"

#include <Preferences.h>
#include "config/node_config.h"

namespace iop {

bool NodeProvisioning::load() {
  if (!config::node::kFieldProfile) return true;
  Preferences storage;
  if (!storage.begin("iop-device", true)) return false;
  const uint8_t version = storage.getUChar("schema", 0);
  const uint8_t node_id = storage.getUChar("node_id", 0);
  const uint8_t points = storage.getUChar("points", 0);
  storage.end();
  return version == 1U && config::node::configureFieldIdentity(node_id, points);
}

}  // namespace iop
