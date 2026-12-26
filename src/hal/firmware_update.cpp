#include "hal/firmware_update.h"
#if IOP_ENABLE_BLUETOOTH
#include <esp_system.h>
#include <mbedtls/base64.h>
#include <mbedtls/pk.h>
#include <cstdio>
#include <cstring>
#include "config/ota_public_key.h"

#define IOP_STRINGIFY_INNER(value) #value
#define IOP_STRINGIFY(value) IOP_STRINGIFY_INNER(value)
namespace iop {
namespace {
constexpr char kProfile[] = IOP_STRINGIFY(IOP_OTA_PROFILE);
// El empaquetador obtiene el perfil de la propia imagen compilada.
constexpr char kMarker[] = "IOP-OTA-PROFILE:" IOP_STRINGIFY(IOP_OTA_PROFILE);

bool validSignature(const BluetoothCommand& cmd) {
  unsigned char signature[80], digest[32];
  size_t signature_size = 0;
  if (mbedtls_base64_decode(signature, sizeof(signature), &signature_size,
                            reinterpret_cast<const uint8_t*>(cmd.signature), strlen(cmd.signature))) return false;
  char manifest[160];
  int length = snprintf(manifest, sizeof(manifest), "IOP-OTA-1\n%s\n%u\n%s\n",
                        kProfile, static_cast<unsigned>(cmd.size), cmd.sha256);
  if (length <= 0 || static_cast<size_t>(length) >= sizeof(manifest) ||
      mbedtls_sha256_ret(reinterpret_cast<const uint8_t*>(manifest), length, digest, 0)) return false;
  mbedtls_pk_context key;
  mbedtls_pk_init(&key);
  bool valid = !mbedtls_pk_parse_public_key(&key, reinterpret_cast<const uint8_t*>(config::kOtaPublicKey),
                                              sizeof(config::kOtaPublicKey)) &&
               !mbedtls_pk_verify(&key, MBEDTLS_MD_SHA256, digest, sizeof(digest), signature, signature_size);
  mbedtls_pk_free(&key);
  return valid;
}
}

const char* FirmwareUpdate::profile() {
  return kMarker + sizeof("IOP-OTA-PROFILE:") - 1;
}

const char* FirmwareUpdate::begin(const BluetoothCommand& cmd) {
  if (active()) return "OTA_BUSY";
  if (strcmp(cmd.profile, profile())) return "OTA_PROFILE";
  auto* target = esp_ota_get_next_update_partition(nullptr);
  if (!target || target == esp_ota_get_running_partition() || cmd.size > target->size) return "OTA_SIZE";
  if (!validSignature(cmd)) return "OTA_SIGNATURE";
  for (size_t i = 0; i < sizeof(expected_hash_); ++i) {
    unsigned value = 0;
    const char pair[] = {cmd.sha256[2*i], cmd.sha256[2*i+1], 0};
    if (strspn(pair, "0123456789abcdef") != 2 || sscanf(pair, "%x", &value) != 1) return "OTA_HEADER";
    expected_hash_[i] = value;
  }
  if (esp_ota_begin(target, OTA_WITH_SEQUENTIAL_WRITES, &handle_) != ESP_OK) return "OTA_FLASH";
  partition_ = target;
  size_ = cmd.size;
  received_ = 0;
  mbedtls_sha256_init(&hash_);
  if (mbedtls_sha256_starts_ret(&hash_, 0)) return "OTA_HASH";
  return nullptr;
}

const char* FirmwareUpdate::write(const BluetoothCommand& cmd) {
  if (!active() || cmd.offset != received_) return "OTA_OFFSET";
  uint8_t bytes[1536];
  size_t length = 0;
  if (mbedtls_base64_decode(bytes, sizeof(bytes), &length,
                            reinterpret_cast<const uint8_t*>(cmd.data), strlen(cmd.data)) ||
      !length || length > size_ - received_) return "OTA_CHUNK";
  if (esp_ota_write(handle_, bytes, length) != ESP_OK) return "OTA_FLASH";
  if (mbedtls_sha256_update_ret(&hash_, bytes, length)) return "OTA_HASH";
  received_ += length;
  return nullptr;
}

const char* FirmwareUpdate::finish() {
  if (!active() || received_ != size_) return "OTA_SIZE";
  uint8_t digest[32];
  if (mbedtls_sha256_finish_ret(&hash_, digest) || memcmp(digest, expected_hash_, sizeof(digest))) return "OTA_HASH";
  const auto* target = partition_;
  auto result = esp_ota_end(handle_);
  partition_ = nullptr;
  mbedtls_sha256_free(&hash_);
  if (result != ESP_OK || esp_ota_set_boot_partition(target) != ESP_OK) return "OTA_FLASH";
  restarting_ = true;
  return nullptr;
}

void FirmwareUpdate::abort() {
  if (!active()) return;
  esp_ota_abort(handle_);
  partition_ = nullptr;
  mbedtls_sha256_free(&hash_);
}

const char* FirmwareUpdate::process(const BluetoothCommand& cmd, uint32_t now) {
  last_activity_ = now;
  const char* error = nullptr;
  switch (cmd.operation) {
    case BluetoothOperation::OtaBegin: error = begin(cmd); break;
    case BluetoothOperation::OtaWrite: error = write(cmd); break;
    case BluetoothOperation::OtaFinish: error = finish(); break;
    case BluetoothOperation::OtaAbort: abort(); break;
    default: return "OPERATION";
  }
  if (error) abort();
  return error;
}

void FirmwareUpdate::update(uint32_t now) {
  if (active() && now - last_activity_ >= 30000) abort();
  if (restarting_ && now - last_activity_ >= 1200) esp_restart();
}
}
#endif
