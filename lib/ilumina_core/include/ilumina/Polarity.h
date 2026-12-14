#pragma once

#include <cstdint>

namespace ilumina {

enum class Level : uint8_t { Low = 0, High = 1 };

// Nível elétrico do pino para o estado lógico do relé.
// Desligado sempre dá o nível que desenergiza a bobina:
// alto em saída ativa em nível baixo, baixo em saída ativa em nível alto.
constexpr Level levelFor(bool on, bool activeLow) {
  return (on != activeLow) ? Level::High : Level::Low;
}

}  // namespace ilumina
