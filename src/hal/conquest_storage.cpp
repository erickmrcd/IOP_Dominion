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

bool loadProvisionedMatch(ConquestRecord& record) {
  Preferences prefs;
  if (!prefs.begin("iop-relay", true)) return false;
  ConquestRecord candidate{};
  candidate.config.match_id = prefs.getUInt("match_id", 0);
  candidate.config.interval_ms = prefs.getUInt("interval_ms", 0);
  const bool key_loaded = prefs.getBytesLength("match_key") == sizeof(candidate.config.key) &&
      prefs.getBytes("match_key", candidate.config.key, sizeof(candidate.config.key)) ==
          sizeof(candidate.config.key);
  prefs.end();
  if (!key_loaded || !validConquestRecord(candidate) || !ConquestStorage::save(candidate)) return false;
  record = candidate;
  return true;
}
}

bool ConquestStorage::load(ConquestRecord& record) {
  Preferences prefs;
  if (!prefs.begin(kNamespace, true)) return loadProvisionedMatch(record);
  if (!prefs.isKey(kKey)) {
    prefs.end();
    return loadProvisionedMatch(record);
  }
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
