#pragma once

#include <cstdint>

namespace ilumina {

// Canal local i (1..N) lê o slot DMX A + i − 1 (PRD, seção 6.2, item 8).
// Canais e slots são 1-based, como na mesa DMX.
constexpr uint16_t slotForChannel(uint16_t address, uint8_t channel) {
  return static_cast<uint16_t>(address + channel - 1);
}

// Canal local (1..N) comandado pelo slot, ou 0 se o slot não comanda nenhum.
constexpr uint8_t channelForSlot(uint16_t address, uint8_t channels, uint16_t slot) {
  return (slot >= address && slot < address + channels)
             ? static_cast<uint8_t>(slot - address + 1)
             : 0;
}

}  // namespace ilumina
