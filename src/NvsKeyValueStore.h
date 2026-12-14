#pragma once

#include <Preferences.h>
#include <ilumina/Ports.h>

// IKeyValueStore sobre a NVS (Preferences), namespace "ilumina".
class NvsKeyValueStore : public ilumina::IKeyValueStore {
 public:
  // false se a NVS não abriu; nesse caso todo get/put falha e o
  // ConfigStore cai no padrão de fábrica.
  bool begin();

  bool getU16(const char* key, uint16_t& out) override;
  bool getU8(const char* key, uint8_t& out) override;
  bool getString(const char* key, char* out, size_t capacity) override;
  bool putU16(const char* key, uint16_t value) override;
  bool putU8(const char* key, uint8_t value) override;
  bool putString(const char* key, const char* value) override;

 private:
  Preferences prefs_;
  bool open_ = false;
};
