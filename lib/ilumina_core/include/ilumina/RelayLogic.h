#pragma once

#include <cstdint>

#include "ilumina/Config.h"

namespace ilumina {

// Decide o estado lógico de cada canal (PRD, seções 6.2 a 6.4).
//
// - Limiar: slot >= L pede ligado; slot < L pede desligado.
// - Confirmação: o canal só muda quando dois quadros consecutivos pedem o mesmo
//   estado novo.
// - Abertura forçada (imediata, sem confirmação): partida, forceOpenAll(),
//   slot ausente no quadro e canal com índice >= N.
//
// Não conhece GPIO nem polaridade; isso é do RelayBank.
class RelayLogic {
 public:
  // outputs: tamanho do mapa de pinos (<= kMaxOutputs). Começa tudo aberto.
  explicit RelayLogic(uint8_t outputs = kMaxOutputs);

  // Aplica A, N e L. Canais que saem de N abrem na hora. Mudar A descarta
  // confirmações pendentes, porque o slot de origem mudou.
  void applyConfig(const Config& config);

  // Quadro válido com start code 0x00. slots[0] é o slot 1; count de 0 a 512.
  void onFrame(const uint8_t* slots, uint16_t count);

  // Perda de sinal, partida ou restore: abre tudo e descarta pendências.
  void forceOpenAll();

  bool isOn(uint8_t index) const;  // index 0-based
  uint8_t outputs() const { return outputs_; }

 private:
  struct Channel {
    bool on;
    uint8_t pendingFrames;  // quadros seguidos pedindo !on
  };

  void open(Channel& channel);

  Channel channels_[kMaxOutputs];
  uint8_t outputs_;
  uint16_t address_;
  uint8_t activeChannels_;
  uint8_t threshold_;
};

}  // namespace ilumina
