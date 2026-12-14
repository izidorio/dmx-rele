// Ilumina — receptor DMX512 que aciona relés. Ver docs/PRD-ilumina.md.
#include <Arduino.h>

#include "App.h"

namespace {
App app;
}

void setup() { app.begin(); }

// Todo o trabalho fica nas tarefas dmx e web criadas pelo App.
void loop() { vTaskDelete(nullptr); }
