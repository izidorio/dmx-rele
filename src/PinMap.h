#pragma once

#include <ilumina/Config.h>
#include <ilumina/RelayBank.h>

// Mapa de pinos compilado da v1 (PRD, seções 9 e 9.1).
// Ordem = canal do aparelho. Módulo relé 3,3 V / 10 A de 1 canal, com o jumper de
// disparo em L: entrada IN ativa em nível baixo. Se o módulo só disparar em nível
// alto, troque activeLow para false em PinMap.cpp.
// Trocar um GPIO ou a polaridade é mudança aqui, não na regra DMX.
namespace pinmap {

constexpr uint8_t kDmxRxPin = 16;      // UART2 RX <- RXD do módulo RS485 para TTL (TXD dele em 3V3)
constexpr uint8_t kRestoreButtonPin = 33;  // reservado; restore fica para change própria

extern const ilumina::OutputPin kRelayPins[];
constexpr uint8_t kRelayCount = 8;

static_assert(kRelayCount == ilumina::kMaxOutputs,
              "o mapa de pinos deve ter kMaxOutputs saídas");

}  // namespace pinmap
