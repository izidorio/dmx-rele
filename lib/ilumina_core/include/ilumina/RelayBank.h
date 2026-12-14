#pragma once

#include <cstdint>

#include "ilumina/Config.h"
#include "ilumina/Ports.h"
#include "ilumina/RelayLogic.h"

namespace ilumina {

// Uma saída do mapa de pinos: GPIO ligado à entrada IN do módulo relé.
struct OutputPin {
  uint8_t gpio;
  bool activeLow;
};

// Leva os estados lógicos do RelayLogic aos GPIO, respeitando a polaridade.
class RelayBank {
 public:
  // pins deve viver tanto quanto o RelayBank. count <= kMaxOutputs.
  RelayBank(IGpio& gpio, const OutputPin* pins, uint8_t count);

  // Partida segura: para cada pino, escreve o nível de desligado e só depois
  // o configura como saída. Deve ser chamado antes de qualquer apply().
  void begin();

  // Escreve só os pinos cujo estado mudou desde a última escrita.
  void apply(const RelayLogic& logic);

  bool isOn(uint8_t index) const;
  uint8_t count() const { return count_; }

 private:
  IGpio& gpio_;
  const OutputPin* pins_;
  uint8_t count_;
  bool begun_;
  bool applied_[kMaxOutputs];
};

}  // namespace ilumina
