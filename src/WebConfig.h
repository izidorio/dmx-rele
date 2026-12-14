#pragma once

#include <WebServer.h>

#include "StatusSnapshot.h"

// Ponto de acesso WPA2 e página de status (PRD, seção 6.5).
//
// ESQUELETO desta change: só GET /, com o retrato atual em texto. Formulário de
// endereço, N, limiar e senha, e o restore de fábrica ficam para change própria.
class WebConfig {
 public:
  using SnapshotFn = StatusSnapshot (*)(void* context);

  WebConfig(SnapshotFn snapshot, void* context);

  // Sobe o AP "Ilumina-XXXX" em 192.168.4.1 com a senha dada e o servidor HTTP.
  bool begin(const char* password);

  // Atende um cliente pendente. Chamado em loop pela tarefa web.
  void handleClient();

  const char* ssid() const { return ssid_; }

 private:
  void handleRoot();

  WebServer server_;
  SnapshotFn snapshot_;
  void* context_;
  char ssid_[16];
};
