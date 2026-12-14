#include "ilumina/RelayLogic.h"

#include "ilumina/ChannelMap.h"

namespace ilumina {

namespace {
constexpr uint8_t kFramesToSwitch = 2;
}  // namespace

RelayLogic::RelayLogic(uint8_t outputs)
    : channels_{},
      outputs_(outputs > kMaxOutputs ? kMaxOutputs : outputs),
      address_(1),
      activeChannels_(0),
      threshold_(255) {
  applyConfig(factoryDefaults());
}

void RelayLogic::open(Channel& channel) {
  channel.on = false;
  channel.pendingFrames = 0;
}

void RelayLogic::applyConfig(const Config& config) {
  const bool addressChanged = config.address != address_;
  address_ = config.address;
  activeChannels_ = config.channels > outputs_ ? outputs_ : config.channels;
  threshold_ = config.threshold;

  for (uint8_t i = 0; i < outputs_; ++i) {
    if (i >= activeChannels_) {
      open(channels_[i]);
    } else if (addressChanged) {
      channels_[i].pendingFrames = 0;
    }
  }
}

void RelayLogic::onFrame(const uint8_t* slots, uint16_t count) {
  for (uint8_t i = 0; i < activeChannels_; ++i) {
    Channel& channel = channels_[i];
    const uint16_t slot = slotForChannel(address_, static_cast<uint8_t>(i + 1));
    if (slot < 1 || slot > count) {
      open(channel);  // slot ausente: abertura forçada
      continue;
    }
    const bool requestOn = slots[slot - 1] >= threshold_;
    if (requestOn == channel.on) {
      channel.pendingFrames = 0;
      continue;
    }
    if (++channel.pendingFrames >= kFramesToSwitch) {
      channel.on = requestOn;
      channel.pendingFrames = 0;
    }
  }
}

void RelayLogic::forceOpenAll() {
  for (uint8_t i = 0; i < outputs_; ++i) {
    open(channels_[i]);
  }
}

bool RelayLogic::isOn(uint8_t index) const {
  return index < outputs_ && channels_[index].on;
}

}  // namespace ilumina
