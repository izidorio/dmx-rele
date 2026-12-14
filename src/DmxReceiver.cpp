#include "DmxReceiver.h"

#include <Arduino.h>
#include <esp_dmx.h>

namespace {
constexpr dmx_port_t kDmxPort = DMX_NUM_2;
}

bool DmxReceiver::begin(uint8_t rxPin) {
  dmx_config_t config = DMX_CONFIG_DEFAULT;
  // Sem personalidades RDM: o Ilumina não responde RDM (fora do escopo da v1).
  if (!dmx_driver_install(kDmxPort, &config, nullptr, 0)) {
    return false;
  }
  // TX e RTS ficam sem pino: a placa nunca dirige a linha DMX.
  installed_ = dmx_set_pin(kDmxPort, DMX_PIN_NO_CHANGE, rxPin, DMX_PIN_NO_CHANGE);
  return installed_;
}

bool DmxReceiver::poll(DmxFrame& frame, uint32_t timeoutMs) {
  (void)frame;
  // TODO(próxima change): dmx_receive() + start code 0x00 + prazo de 1 s.
  vTaskDelay(pdMS_TO_TICKS(timeoutMs));
  return false;
}

bool DmxReceiver::signalPresent() const { return false; }
