#include "ilumina/Config.h"

#include <cstring>

namespace ilumina {

namespace {
constexpr char kFactoryPassword[] = "ilumina123";

size_t boundedLength(const char* text) {
  size_t length = 0;
  while (length <= kMaxPasswordLength && text[length] != '\0') {
    ++length;
  }
  return length;
}
}  // namespace

Config factoryDefaults() {
  Config config{};
  config.address = 1;
  config.channels = 4;
  config.threshold = 128;
  std::memcpy(config.password, kFactoryPassword, sizeof(kFactoryPassword));
  return config;
}

uint16_t maxAddressFor(uint8_t channels) {
  if (channels == 0 || channels > kUniverseSize) {
    return 0;
  }
  return static_cast<uint16_t>(kUniverseSize - channels + 1);
}

ConfigError validate(const Config& config, uint8_t maxOutputs) {
  if (config.channels < 1 || config.channels > maxOutputs) {
    return ConfigError::ChannelsOutOfRange;
  }
  if (config.address < 1 || config.address > maxAddressFor(config.channels)) {
    return ConfigError::AddressOutOfRange;
  }
  if (config.threshold < kMinThreshold) {
    return ConfigError::ThresholdOutOfRange;
  }
  const size_t length = boundedLength(config.password);
  if (length < kMinPasswordLength || length > kMaxPasswordLength) {
    return ConfigError::PasswordLength;
  }
  return ConfigError::None;
}

bool setPassword(Config& config, const char* password) {
  const size_t length = boundedLength(password);
  if (length > kMaxPasswordLength) {
    return false;
  }
  std::memcpy(config.password, password, length);
  config.password[length] = '\0';
  return true;
}

bool operator==(const Config& a, const Config& b) {
  return a.address == b.address && a.channels == b.channels &&
         a.threshold == b.threshold &&
         std::strncmp(a.password, b.password, sizeof(a.password)) == 0;
}

}  // namespace ilumina
