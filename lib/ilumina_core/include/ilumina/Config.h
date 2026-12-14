#pragma once

#include <cstddef>
#include <cstdint>

namespace ilumina {

constexpr uint16_t kUniverseSize = 512;
constexpr uint8_t kMaxOutputs = 8;  // tamanho do mapa de pinos da v1
constexpr uint8_t kMinThreshold = 1;
constexpr size_t kMinPasswordLength = 8;   // WPA2-PSK
constexpr size_t kMaxPasswordLength = 63;  // WPA2-PSK

// Configuração persistente do aparelho (PRD, seção 6.2, 6.3 e 6.5).
struct Config {
  uint16_t address;   // A: primeiro slot DMX (1-based)
  uint8_t channels;   // N: quantidade de canais
  uint8_t threshold;  // L: valor mínimo que liga o relé
  char password[kMaxPasswordLength + 1];  // senha do ponto de acesso
};

enum class ConfigError : uint8_t {
  None,
  ChannelsOutOfRange,
  AddressOutOfRange,
  ThresholdOutOfRange,
  PasswordLength,
  StorageFailure,
};

// A = 1, N = 4, L = 128, senha "ilumina123".
Config factoryDefaults();

// Maior endereço que ainda cabe N slots no universo: 512 − N + 1.
uint16_t maxAddressFor(uint8_t channels);

// Única fonte das faixas válidas. maxOutputs é o tamanho do mapa de pinos.
ConfigError validate(const Config& config, uint8_t maxOutputs = kMaxOutputs);

// Copia a senha para config.password. Retorna false, sem alterar, se não couber.
bool setPassword(Config& config, const char* password);

bool operator==(const Config& a, const Config& b);
inline bool operator!=(const Config& a, const Config& b) { return !(a == b); }

}  // namespace ilumina
