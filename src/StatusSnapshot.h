#pragma once

#include <cstdint>

#include <ilumina/Config.h>

// Retrato do estado publicado pela tarefa dmx e lido pela página.
// Não carrega a senha do Wi-Fi.
struct StatusSnapshot {
  bool signalPresent;
  uint16_t address;
  uint8_t channels;
  uint8_t threshold;
  bool slotPresent[ilumina::kMaxOutputs];
  uint8_t slotValue[ilumina::kMaxOutputs];
  bool relayOn[ilumina::kMaxOutputs];
};
