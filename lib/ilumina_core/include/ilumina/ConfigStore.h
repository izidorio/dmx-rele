#pragma once

#include "ilumina/Config.h"
#include "ilumina/Ports.h"

namespace ilumina {

// Lê e grava a configuração num IKeyValueStore (NVS na placa).
class ConfigStore {
 public:
  explicit ConfigStore(IKeyValueStore& store, uint8_t maxOutputs = kMaxOutputs);

  // Configuração gravada; padrão de fábrica se faltar chave, a leitura falhar
  // ou algum valor estiver fora da faixa.
  Config load() const;

  // Valida antes de gravar. Valor inválido não toca no que está gravado.
  ConfigError save(const Config& config);

 private:
  IKeyValueStore& store_;
  uint8_t maxOutputs_;
};

}  // namespace ilumina
