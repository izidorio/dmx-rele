#include "ArduinoGpio.h"

#include <Arduino.h>

void ArduinoGpio::write(uint8_t gpio, ilumina::Level level) {
  // Com o pino ainda em entrada, digitalWrite só grava o registrador de saída;
  // o nível vale no instante em que setOutput() liga o driver do pino.
  digitalWrite(gpio, level == ilumina::Level::High ? HIGH : LOW);
}

void ArduinoGpio::setOutput(uint8_t gpio) { pinMode(gpio, OUTPUT); }
