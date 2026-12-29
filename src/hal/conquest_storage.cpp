#include "hal/conquest_storage.h"

#include <Preferences.h>

namespace iop {
namespace {
struct Snapshot {
  uint32_t schema = 1;
  ConquestRecord record{};
};
constexpr char kNamespace[] = "iop-conquest";
constexpr char kKey[] = "match";
}

bool ConquestStorage::load(ConquestRecord& record) {
  Preferences prefs;
  if (!prefs.begin(kNamespace, true)) return false;
  Snapshot snapshot{};
  const bool read = prefs.getBytesLength(kKey) == sizeof(snapshot) &&
                    prefs.getBytes(kKey, &snapshot, sizeof(snapshot)) == sizeof(snapshot);
  prefs.end();
  if (!read || snapshot.schema != 1 || !validConquestRecord(snapshot.record)) return false;
  record = snapshot.record;
  return true;
}

bool ConquestStorage::save(const ConquestRecord& record) {
  if (!validConquestRecord(record)) return false;
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return false;
  Snapshot snapshot{};
  snapshot.record = record;
  const bool written = prefs.putBytes(kKey, &snapshot, sizeof(snapshot)) == sizeof(snapshot);
  prefs.end();
  return written;
}
}  // namespace iop
