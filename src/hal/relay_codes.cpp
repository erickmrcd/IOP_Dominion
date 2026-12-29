#include "hal/relay_codes.h"

#include <mbedtls/md.h>

namespace iop {

uint32_t conquestCode(const ConquestConfig& match, const Team team, const uint8_t source,
                      const uint8_t destination, const uint8_t relay) {
  const uint8_t input[] = {'I', 'O', 'P', 1,
      static_cast<uint8_t>(match.match_id >> 24), static_cast<uint8_t>(match.match_id >> 16),
      static_cast<uint8_t>(match.match_id >> 8), static_cast<uint8_t>(match.match_id),
      static_cast<uint8_t>(team), source, destination, relay};
  uint8_t digest[32];
  if (mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),
                     match.key, sizeof(match.key), input, sizeof(input), digest) != 0)
    return UINT32_MAX;
  const uint32_t value = static_cast<uint32_t>(digest[0]) << 24 |
                         static_cast<uint32_t>(digest[1]) << 16 |
                         static_cast<uint32_t>(digest[2]) << 8 | digest[3];
  // Prefijo disjunto por origen, equipo y relevo para los dos nodos del escenario.
  const unsigned context = 1U + (source - 1U) * 2U * kConquestRelays +
                           (team == Team::Red ? kConquestRelays : 0U) + relay - 1U;
  return context * 1000000U + value % 1000000U;
}

}  // namespace iop
