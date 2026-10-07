#include "ble/ble_manager.h"
#include "config/ble_config.h"
#include "app/ble_application_api.h"

#if defined(ARDUINO_ARCH_ESP32) && IOP_ENABLE_BLE
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <nimble/nimble/host/services/gap/include/services/gap/ble_svc_gap.h>
#include <atomic>
#include <stdio.h>
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace iop::ble {
struct BleManager::Impl {
  static_assert(config::ble::kMaxConnections == 1, "v1 is a single-admin connection profile");
  struct Event {
    uint8_t bytes[kCommandHeaderSize + kConfigSize]{};
    size_t size = 0;
    uint32_t session = 0;
    bool authenticated = false;
    bool config_endpoint = false;
  };
  StaticQueue_t queue_control{};
  uint8_t queue_storage[config::ble::kQueueDepth * sizeof(Event)]{};
  QueueHandle_t queue = nullptr;
  std::atomic<uint32_t> session{0};
  std::atomic<bool> connected{false}, authenticated{false}, overflow{false}, force{true};
  Event rejected_event{};
  bool rejection_pending = false;
  NimBLEServer* server = nullptr;
  NimBLEAdvertising* advertising = nullptr;
  NimBLECharacteristic* chars[6]{};  // identity, status, remotes, config, diagnostics, response
  Packet cache[6]{};
  Packet last_notified[6]{};
  portMUX_TYPE cache_lock = portMUX_INITIALIZER_UNLOCKED;
  bool initialized = false, gatt_created = false, name_correct = false, advertising_verified = false;
  uint32_t last_publish_ms = 0;
  char name[24]{};

  void setCache(size_t index, const Packet& packet) {
    portENTER_CRITICAL(&cache_lock);
    cache[index] = packet;
    portEXIT_CRITICAL(&cache_lock);
  }
  Packet getCache(size_t index) {
    Packet packet;
    portENTER_CRITICAL(&cache_lock);
    packet = cache[index];
    portEXIT_CRITICAL(&cache_lock);
    return packet;
  }
  struct ServerCallbacks : NimBLEServerCallbacks {
    Impl* owner = nullptr;
    void onConnect(NimBLEServer*, NimBLEConnInfo&) override {
      owner->authenticated.store(false);
      owner->session.fetch_add(1);
      owner->connected.store(true);
      owner->force.store(true);
    }
    void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) override {
      owner->connected.store(false);
      owner->authenticated.store(false);
      owner->session.fetch_add(1);  // Invalidate queued commands from the disconnected peer.
    }
    void onAuthenticationComplete(NimBLEConnInfo& info) override {
      owner->authenticated.store(info.isEncrypted() && info.isAuthenticated());
    }
  } server_callbacks;
  struct CharacteristicCallbacks : NimBLECharacteristicCallbacks {
    Impl* owner = nullptr;
    int index = -1;
    bool config_endpoint = false;
    void onRead(NimBLECharacteristic* characteristic, NimBLEConnInfo&) override {
      if (index < 0) return;
      const Packet packet = owner->getCache(size_t(index));
      characteristic->setValue(packet.bytes, packet.size);
    }
    void onSubscribe(NimBLECharacteristic*, NimBLEConnInfo&, uint16_t) override {
      owner->force.store(true);
    }
    void onWrite(NimBLECharacteristic* characteristic, NimBLEConnInfo& info) override {
      // getValue() is a bounded NimBLEAttValue copy, never Arduino String/JSON.
      const auto value = characteristic->getValue();
      Event event;
      event.size = value.size();
      const size_t copied = event.size < sizeof(event.bytes) ? event.size : sizeof(event.bytes);
      if (copied) memcpy(event.bytes, value.data(), copied);
      event.session = owner->session.load();
      event.authenticated = info.isEncrypted() && info.isAuthenticated();
      event.config_endpoint = config_endpoint;
      if (xQueueSend(owner->queue, &event, 0) != pdTRUE) {
        owner->overflow.store(true);
        // No domain work in callback. Runtime reports latest rejected request.
        portENTER_CRITICAL(&owner->cache_lock);
        owner->rejected_event = event;
        owner->rejection_pending = true;
        portEXIT_CRITICAL(&owner->cache_lock);
      }
      // Writes are commands; reading configuration always returns the accepted snapshot.
      if (config_endpoint) onRead(characteristic, info);
    }
  } callbacks[7];

  NimBLECharacteristic* make(NimBLEService* service, const char* uuid,
                              uint32_t properties, int index, size_t callback_index) {
    auto* characteristic = service->createCharacteristic(uuid, properties, config::ble::kMaxPacketSize);
    if (!characteristic) return nullptr;
    auto& callback = callbacks[callback_index];
    callback.owner = this; callback.index = index; callback.config_endpoint = index == 3;
    characteristic->setCallbacks(&callback);
    return characteristic;
  }
  void respond(Command command, uint16_t id, Result result) {
    const Packet packet = encodeResponse(command, id, result);
    setCache(5, packet);
    chars[5]->setValue(packet.bytes, packet.size);
    if (connected.load()) chars[5]->notify(packet.bytes, packet.size);
    if constexpr (config::ble::kVerboseLogging)
      Serial.printf("[BLE] command=%u id=%u result=%u\n", unsigned(command), id, unsigned(result));
  }
  void publish(const Snapshot& snapshot, bool forced, bool allow_notifications = true) {
    const Packet packets[] = {encodeIdentity(snapshot), encodeStatus(snapshot), encodeRemotes(snapshot),
      encodeConfig(snapshot.match, snapshot.node), encodeDiagnostics(snapshot)};
    for (size_t i = 0; i < 5; ++i) {
      if (!chars[i]) continue;
      setCache(i, packets[i]);
      // NimBLE owns value synchronization. Notifications contain explicit codec bytes.
      chars[i]->setValue(packets[i].bytes, packets[i].size);
      if (i != 1 && i != 2 && i != 4) continue;
      Packet comparison = packets[i];
      if (i == 4) memset(comparison.bytes + 4, 0, 4);  // Uptime alone is not a change.
      const bool changed = comparison.size != last_notified[i].size ||
        memcmp(comparison.bytes, last_notified[i].bytes, comparison.size) != 0;
      if (allow_notifications && (forced || changed) && connected.load() &&
          chars[i]->notify(packets[i].bytes, packets[i].size)) last_notified[i] = comparison;
    }
  }
};

bool BleManager::begin(uint8_t node_id) {
  static Impl instance;  // One radio stack and statically allocated application queue per board.
  impl_ = &instance;
  if (impl_->initialized)
    return impl_->gatt_created && impl_->advertising_verified && impl_->name_correct;
  impl_->queue = xQueueCreateStatic(config::ble::kQueueDepth, sizeof(Impl::Event),
                                   impl_->queue_storage, &impl_->queue_control);
  if (!impl_->queue) return false;
  snprintf(impl_->name, sizeof(impl_->name), "%s%02u", config::ble::kDeviceNamePrefix, node_id);
  if (!NimBLEDevice::init(impl_->name)) return false;
  impl_->initialized = true;
  NimBLEDevice::setMTU(config::ble::kPreferredMtu);
#if IOP_ENABLE_BLE_SECURITY
  NimBLEDevice::setSecurityAuth(true, true, true);  // bonding, MITM, secure connections
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
  NimBLEDevice::setSecurityPasskey(IOP_BLE_PASSKEY);
#endif
  impl_->server = NimBLEDevice::createServer();
  if (!impl_->server) return false;
  impl_->server_callbacks.owner = impl_;
  impl_->server->setCallbacks(&impl_->server_callbacks, false);
  auto* device = impl_->server->createService(kDeviceService);
  auto* status = impl_->server->createService(kStatusService);
  auto* configuration = impl_->server->createService(kConfigService);
  auto* diagnostics = config::ble::kDiagnostics ? impl_->server->createService(kDiagnosticsService) : nullptr;
  auto* maintenance = impl_->server->createService(kMaintenanceService);
  if (!device || !status || !configuration || !maintenance || (config::ble::kDiagnostics && !diagnostics)) return false;
  const uint32_t read_notify = NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY;
  uint32_t write = NIMBLE_PROPERTY::WRITE;
#if IOP_ENABLE_BLE_SECURITY
  write |= NIMBLE_PROPERTY::WRITE_ENC | NIMBLE_PROPERTY::WRITE_AUTHEN;
#endif
  impl_->chars[0] = impl_->make(device, kIdentityCharacteristic, NIMBLE_PROPERTY::READ, 0, 0);
  impl_->chars[1] = impl_->make(status, kStatusCharacteristic, read_notify, 1, 1);
  impl_->chars[2] = impl_->make(status, kRemotesCharacteristic, read_notify, 2, 2);
  impl_->chars[3] = impl_->make(configuration, kConfigCharacteristic,
                               NIMBLE_PROPERTY::READ | (config::ble::kConfigWrites ? write : 0), 3, 3);
  if (diagnostics) impl_->chars[4] = impl_->make(diagnostics, kDiagnosticsCharacteristic, read_notify, 4, 4);
  impl_->chars[5] = impl_->make(maintenance, kResponseCharacteristic, read_notify, 5, 5);
  auto* command = impl_->make(maintenance, kCommandCharacteristic, write, -1, 6);
  for (size_t i = 0; i < 6; ++i) if (!impl_->chars[i] && (i != 4 || diagnostics)) return false;
  if (!command) return false;
  if (!device->start() || !status->start() || !configuration->start() || !maintenance->start() ||
      (diagnostics && !diagnostics->start())) return false;
  impl_->gatt_created = true;
  impl_->advertising = NimBLEDevice::getAdvertising();
  // Legacy advertising: flags + 128-bit service UUID; name in scan response.
  NimBLEAdvertisementData advertisement, scan_response;
  advertisement.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
  const bool uuid_ok = advertisement.addServiceUUID(kDeviceService);
  const bool name_ok = scan_response.setName(impl_->name);
  impl_->name_correct = name_ok && strcmp(ble_svc_gap_device_name(), impl_->name) == 0;
  impl_->advertising->enableScanResponse(true);
  impl_->advertising->setMinInterval(config::ble::kAdvertisingIntervalUnits);
  impl_->advertising->setMaxInterval(config::ble::kAdvertisingIntervalUnits);
  const bool data_ok = impl_->advertising->setAdvertisementData(advertisement) &&
                       impl_->advertising->setScanResponseData(scan_response);
  impl_->advertising_verified = uuid_ok && name_ok && data_ok && impl_->advertising->start() &&
                                impl_->advertising->isAdvertising();
  return impl_->advertising_verified && impl_->name_correct;
}

void BleManager::update(BleApplicationApi& application, uint32_t now_ms) {
  if (!impl_ || !impl_->gatt_created || !impl_->advertising) return;
  if (!impl_->connected.load() && !impl_->advertising->isAdvertising()) impl_->advertising->start();
  bool forced = impl_->force.exchange(false);
  Impl::Event event;
  for (uint8_t budget = 0; budget < config::ble::kCommandBudgetPerLoop &&
        xQueueReceive(impl_->queue, &event, 0) == pdTRUE; ++budget) {
    if (!impl_->connected.load() || event.session != impl_->session.load()) continue;
    Request request;
    Result result = decodeRequest(event.bytes, event.size, request);
    if (result == Result::Success && event.config_endpoint && request.command != Command::SetConfig)
      result = Result::InvalidArgument;
    if (result == Result::Success) {
      result = executeBleRequest(application, request,
        event.authenticated && impl_->authenticated.load(), now_ms);
    }
    // Cache refreshed before acknowledgement: app may immediately read the result domain.
    impl_->publish(application.bleSnapshot(now_ms), false, false);
    if (event.session == impl_->session.load() && impl_->connected.load())
      impl_->respond(request.command, request.request_id, result);
    forced = forced || request.command == Command::RequestSnapshot;
  }
  portENTER_CRITICAL(&impl_->cache_lock);
  const bool rejected = impl_->rejection_pending;
  const auto rejection = impl_->rejected_event;
  impl_->rejection_pending = false;
  portEXIT_CRITICAL(&impl_->cache_lock);
  if (rejected && impl_->connected.load() && rejection.session == impl_->session.load()) {
    Request request;
    decodeRequest(rejection.bytes, rejection.size, request);
    impl_->respond(request.command, request.request_id, Result::Rejected);
  }
  if (forced || now_ms - impl_->last_publish_ms >= config::ble::kNotificationIntervalMs) {
    impl_->publish(application.bleSnapshot(now_ms), forced);
    impl_->last_publish_ms = now_ms;
  }
}
Health BleManager::health() const {
  Health h;
  if (!impl_) return h;
  h.initialized = impl_->initialized; h.gatt_created = impl_->gatt_created;
  h.name_correct = impl_->name_correct; h.advertising_verified = impl_->advertising_verified;
  h.advertising = impl_->advertising && impl_->advertising->isAdvertising();
  h.connected = impl_->connected.load(); h.queue_overflow = impl_->overflow.load();
  return h;
}
void BleManager::clearTransientErrors() { if (impl_) impl_->overflow.store(false); }
}  // namespace iop::ble
#else
namespace iop::ble {
bool BleManager::begin(uint8_t) { return false; }
void BleManager::update(BleApplicationApi&, uint32_t) {}
Health BleManager::health() const { return Health{}; }
void BleManager::clearTransientErrors() {}
}  // namespace iop::ble
#endif
