#include "ilumina/RelayBank.h"

#include "ilumina/Polarity.h"

namespace ilumina {

RelayBank::RelayBank(IGpio& gpio, const OutputPin* pins, uint8_t count)
    : gpio_(gpio),
      pins_(pins),
      count_(count > kMaxOutputs ? kMaxOutputs : count),
      begun_(false),
      applied_{} {}

void RelayBank::begin() {
  for (uint8_t i = 0; i < count_; ++i) {
    const OutputPin& pin = pins_[i];
    gpio_.write(pin.gpio, levelFor(false, pin.activeLow));
    gpio_.setOutput(pin.gpio);
    applied_[i] = false;
  }
  begun_ = true;
}

void RelayBank::apply(const RelayLogic& logic) {
  if (!begun_) {
    return;  // nenhum pino vira saída fora de begin()
  }
  for (uint8_t i = 0; i < count_; ++i) {
    const bool on = logic.isOn(i);
    if (on == applied_[i]) {
      continue;
    }
    gpio_.write(pins_[i].gpio, levelFor(on, pins_[i].activeLow));
    applied_[i] = on;
  }
}

bool RelayBank::isOn(uint8_t index) const {
  return index < count_ && applied_[index];
}

}  // namespace ilumina
