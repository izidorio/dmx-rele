#pragma once

#include <ilumina/Config.h>
#include <ilumina/RelayBank.h>

// Mapa de pinos compilado da v1 (PRD, seções 9 e 9.1).
// Ordem = canal do aparelho. Módulo relé 5 V de 1 canal, entrada IN ativa em nível baixo.
// Trocar um GPIO ou a polaridade é mudança aqui, não na regra DMX.
namespace pinmap {

constexpr uint8_t kDmxRxPin = 16;      // UART2 RX <- RO do transceptor RS485
constexpr uint8_t kRestoreButtonPin = 33;  // reservado; restore fica para change própria

extern const ilumina::OutputPin kRelayPins[];
constexpr uint8_t kRelayCount = 8;

static_assert(kRelayCount == ilumina::kMaxOutputs,
              "o mapa de pinos deve ter kMaxOutputs saídas");

}  // namespace pinmap
