#include "WebConfig.h"

#include <WiFi.h>

namespace {
const IPAddress kApIp(192, 168, 4, 1);
const IPAddress kApMask(255, 255, 255, 0);
}  // namespace

WebConfig::WebConfig(SnapshotFn snapshot, void* context)
    : server_(80), snapshot_(snapshot), context_(context), ssid_{} {}

bool WebConfig::begin(const char* password) {
  uint8_t mac[6];
  WiFi.mode(WIFI_AP);
  WiFi.softAPmacAddress(mac);
  snprintf(ssid_, sizeof(ssid_), "Ilumina-%02X%02X", mac[4], mac[5]);

  if (!WiFi.softAPConfig(kApIp, kApIp, kApMask)) return false;
  if (!WiFi.softAP(ssid_, password)) return false;

  server_.on("/", HTTP_GET, [this]() { handleRoot(); });
  server_.onNotFound([this]() { server_.send(404, "text/plain; charset=utf-8", "Não encontrado"); });
  server_.begin();
  return true;
}

void WebConfig::handleClient() { server_.handleClient(); }

void WebConfig::handleRoot() {
  const StatusSnapshot s = snapshot_(context_);

  String html;
  html.reserve(1600);
  html += F("<!DOCTYPE html><html lang=\"pt-BR\"><head><meta charset=\"utf-8\">"
            "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
            "<meta http-equiv=\"refresh\" content=\"2\"><title>Ilumina</title></head><body>"
            "<h1>Ilumina</h1>");
  html += F("<p>Sinal DMX: <strong>");
  html += s.signalPresent ? F("presente") : F("ausente");
  html += F("</strong></p><p>Endereço: ");
  html += s.address;
  html += F(" &middot; Canais: ");
  html += s.channels;
  html += F(" &middot; Limiar: ");
  html += s.threshold;
  html += F("</p><table border=\"1\" cellpadding=\"4\"><tr><th>Canal</th><th>Slot</th>"
            "<th>Valor</th><th>Relé</th></tr>");
  for (uint8_t i = 0; i < s.channels && i < ilumina::kMaxOutputs; ++i) {
    html += F("<tr><td>");
    html += i + 1;
    html += F("</td><td>");
    html += s.address + i;
    html += F("</td><td>");
    if (s.slotPresent[i]) {
      html += s.slotValue[i];
    } else {
      html += F("&mdash;");
    }
    html += F("</td><td>");
    html += s.relayOn[i] ? F("ligado") : F("desligado");
    html += F("</td></tr>");
  }
  html += F("</table><p><small>Configuração pela página ainda não disponível nesta versão.</small></p>"
            "</body></html>");
  server_.send(200, "text/html; charset=utf-8", html);
}
