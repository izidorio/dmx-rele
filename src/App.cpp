#include "App.h"

#include <Arduino.h>

#include <ilumina/ChannelMap.h>

#include "PinMap.h"

namespace {
constexpr uint32_t kDmxPollMs = 100;
constexpr uint32_t kDmxStack = 4096;
constexpr uint32_t kWebStack = 6144;
constexpr UBaseType_t kDmxPriority = 5;
constexpr UBaseType_t kWebPriority = 1;
constexpr BaseType_t kDmxCore = 1;
constexpr BaseType_t kWebCore = 0;

DmxFrame frameBuffer;  // 514 bytes; fora da pilha da tarefa
}  // namespace

App::App()
    : configStore_(nvs_, pinmap::kRelayCount),
      relays_(gpio_, pinmap::kRelayPins, pinmap::kRelayCount),
      logic_(pinmap::kRelayCount),
      web_(&App::snapshotThunk, this),
      config_(ilumina::factoryDefaults()) {}

void App::begin() {
  // 1. Relés primeiro: nível de desligado em cada pino antes de virar saída.
  relays_.begin();

  // 2. Configuração. NVS que não abre cai no padrão de fábrica.
  nvs_.begin();
  config_ = configStore_.load();
  logic_.applyConfig(config_);
  logic_.forceOpenAll();
  relays_.apply(logic_);
  publish(nullptr);

  configQueue_ = xQueueCreate(1, sizeof(ilumina::Config));

  // 3. DMX só escuta. Falha aqui deixa tudo aberto (signalPresent() fica false).
  if (!dmx_.begin(pinmap::kDmxRxPin)) {
    log_e("falha ao instalar o driver DMX");
  }

  // 4. Wi-Fi. Falha aqui não afeta DMX nem relés.
  if (!web_.begin(config_.password)) {
    log_e("falha ao subir o ponto de acesso");
  }

  xTaskCreatePinnedToCore(&App::dmxTask, "dmx", kDmxStack, this, kDmxPriority, nullptr, kDmxCore);
  xTaskCreatePinnedToCore(&App::webTask, "web", kWebStack, this, kWebPriority, nullptr, kWebCore);
}

void App::requestConfig(const ilumina::Config& config) {
  if (configQueue_ != nullptr) {
    xQueueOverwrite(configQueue_, &config);
  }
}

StatusSnapshot App::snapshot() const {
  portENTER_CRITICAL(&snapshotLock_);
  const StatusSnapshot copy = snapshot_;
  portEXIT_CRITICAL(&snapshotLock_);
  return copy;
}

void App::dmxTask(void* self) { static_cast<App*>(self)->runDmx(); }
void App::webTask(void* self) { static_cast<App*>(self)->runWeb(); }
StatusSnapshot App::snapshotThunk(void* self) { return static_cast<App*>(self)->snapshot(); }

void App::applyPendingConfig() {
  ilumina::Config pending;
  if (xQueueReceive(configQueue_, &pending, 0) == pdTRUE) {
    config_ = pending;
    logic_.applyConfig(config_);
  }
}

void App::runDmx() {
  for (;;) {
    applyPendingConfig();
    const bool gotFrame = dmx_.poll(frameBuffer, kDmxPollMs);
    if (gotFrame) {
      logic_.onFrame(frameBuffer.slots, frameBuffer.slotCount);
    } else if (!dmx_.signalPresent()) {
      logic_.forceOpenAll();
    }
    relays_.apply(logic_);
    publish(gotFrame ? &frameBuffer : nullptr);
  }
}

void App::runWeb() {
  for (;;) {
    web_.handleClient();
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

void App::publish(const DmxFrame* frame) {
  StatusSnapshot next{};
  next.signalPresent = dmx_.signalPresent();
  next.address = config_.address;
  next.channels = config_.channels;
  next.threshold = config_.threshold;
  for (uint8_t i = 0; i < ilumina::kMaxOutputs; ++i) {
    const uint16_t slot = ilumina::slotForChannel(config_.address, static_cast<uint8_t>(i + 1));
    next.slotPresent[i] = frame != nullptr && i < config_.channels && slot <= frame->slotCount;
    next.slotValue[i] = next.slotPresent[i] ? frame->slots[slot - 1] : 0;
    next.relayOn[i] = relays_.isOn(i);
  }

  portENTER_CRITICAL(&snapshotLock_);
  if (frame == nullptr && snapshot_.signalPresent == next.signalPresent) {
    // sem quadro novo: mantém os últimos valores de slot vistos
    for (uint8_t i = 0; i < ilumina::kMaxOutputs; ++i) {
      next.slotPresent[i] = snapshot_.slotPresent[i] && next.signalPresent;
      next.slotValue[i] = snapshot_.slotValue[i];
    }
  }
  snapshot_ = next;
  portEXIT_CRITICAL(&snapshotLock_);
}
