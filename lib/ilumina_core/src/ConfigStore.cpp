#include "ilumina/ConfigStore.h"

namespace ilumina {

namespace {
constexpr char kKeyAddress[] = "addr";
constexpr char kKeyChannels[] = "n";
constexpr char kKeyThreshold[] = "thr";
constexpr char kKeyPassword[] = "pass";
}  // namespace

ConfigStore::ConfigStore(IKeyValueStore& store, uint8_t maxOutputs)
    : store_(store), maxOutputs_(maxOutputs) {}

Config ConfigStore::load() const {
  Config config{};
  const bool complete =
      store_.getU16(kKeyAddress, config.address) &&
      store_.getU8(kKeyChannels, config.channels) &&
      store_.getU8(kKeyThreshold, config.threshold) &&
      store_.getString(kKeyPassword, config.password, sizeof(config.password));
  if (!complete || validate(config, maxOutputs_) != ConfigError::None) {
    return factoryDefaults();
  }
  return config;
}

ConfigError ConfigStore::save(const Config& config) {
  const ConfigError error = validate(config, maxOutputs_);
  if (error != ConfigError::None) {
    return error;
  }
  const bool written = store_.putU16(kKeyAddress, config.address) &&
                       store_.putU8(kKeyChannels, config.channels) &&
                       store_.putU8(kKeyThreshold, config.threshold) &&
                       store_.putString(kKeyPassword, config.password);
  return written ? ConfigError::None : ConfigError::StorageFailure;
}

}  // namespace ilumina
