#pragma once

#include <ilumina/Ports.h>

// IGpio sobre digitalWrite/pinMode.
class ArduinoGpio : public ilumina::IGpio {
 public:
  void write(uint8_t gpio, ilumina::Level level) override;
  void setOutput(uint8_t gpio) override;
};
