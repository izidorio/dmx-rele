#pragma once

#include <cstdint>

#include <ilumina/Config.h>

// Quadro DMX válido (start code 0x00). slots[0] é o slot 1.
struct DmxFrame {
  uint16_t slotCount;
  uint8_t slots[ilumina::kUniverseSize];
};

// Recepção DMX512 na UART2, só escuta (PRD, seção 6.1).
//
// ESQUELETO desta change: instala o driver esp_dmx com RX no GPIO16 e sem
// TX/RTS (o driver RS485 fica desligado no hardware), mas ainda não lê quadros.
// poll() sempre devolve "nenhum quadro" e signalPresent() é sempre false, então
// todos os relés ficam abertos. Ler o quadro, validar o start code e o prazo de
// 1 s é a próxima change (recepção DMX ponta a ponta).
class DmxReceiver {
 public:
  bool begin(uint8_t rxPin);

  // Espera até timeoutMs por um quadro válido. true e frame preenchido se chegou.
  bool poll(DmxFrame& frame, uint32_t timeoutMs);

  // Houve quadro válido há menos de 1 s.
  bool signalPresent() const;

 private:
  bool installed_ = false;
};
