#pragma once

#include <cstddef>
#include <cstdint>

#include "ilumina/Polarity.h"

namespace ilumina {

// Acesso aos pinos de saída. Implementado sobre Arduino em src/ e por fakes nos testes.
class IGpio {
 public:
  virtual ~IGpio() = default;
  virtual void write(uint8_t gpio, Level level) = 0;
  virtual void setOutput(uint8_t gpio) = 0;
};

// Armazenamento chave-valor não volátil. Implementado sobre a NVS em src/.
// Os get retornam false se a chave não existe ou a leitura falha.
class IKeyValueStore {
 public:
  virtual ~IKeyValueStore() = default;
  virtual bool getU16(const char* key, uint16_t& out) = 0;
  virtual bool getU8(const char* key, uint8_t& out) = 0;
  virtual bool getString(const char* key, char* out, size_t capacity) = 0;
  virtual bool putU16(const char* key, uint16_t value) = 0;
  virtual bool putU8(const char* key, uint8_t value) = 0;
  virtual bool putString(const char* key, const char* value) = 0;
};

}  // namespace ilumina
