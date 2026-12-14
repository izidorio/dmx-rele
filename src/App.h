#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include <ilumina/Config.h>
#include <ilumina/ConfigStore.h>
#include <ilumina/RelayBank.h>
#include <ilumina/RelayLogic.h>

#include "ArduinoGpio.h"
#include "DmxReceiver.h"
#include "NvsKeyValueStore.h"
#include "StatusSnapshot.h"
#include "WebConfig.h"

// Liga os módulos (PRD, seção 8) e cria as tarefas FreeRTOS (design, D6):
// - dmx: núcleo 1, prioridade 5. Lê o DmxReceiver, decide e escreve os relés.
// - web: núcleo 0, prioridade 1. Atende a página.
class App {
 public:
  App();

  void begin();

  // Pede uma configuração nova; a tarefa dmx aplica antes do próximo quadro.
  // A configuração deve vir validada.
  void requestConfig(const ilumina::Config& config);

  StatusSnapshot snapshot() const;

 private:
  static void dmxTask(void* self);
  static void webTask(void* self);
  static StatusSnapshot snapshotThunk(void* self);

  void runDmx();
  void runWeb();
  void applyPendingConfig();
  void publish(const DmxFrame* frame);

  ArduinoGpio gpio_;
  NvsKeyValueStore nvs_;
  ilumina::ConfigStore configStore_;
  ilumina::RelayBank relays_;
  ilumina::RelayLogic logic_;
  DmxReceiver dmx_;
  WebConfig web_;

  ilumina::Config config_;  // só a tarefa dmx escreve depois de begin()
  QueueHandle_t configQueue_ = nullptr;

  mutable portMUX_TYPE snapshotLock_ = portMUX_INITIALIZER_UNLOCKED;
  StatusSnapshot snapshot_{};
};
