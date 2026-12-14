#include "NvsKeyValueStore.h"

#include <cstring>

namespace {
constexpr char kNamespace[] = "ilumina";
}

bool NvsKeyValueStore::begin() {
  open_ = prefs_.begin(kNamespace, /*readOnly=*/false);
  return open_;
}

bool NvsKeyValueStore::getU16(const char* key, uint16_t& out) {
  if (!open_ || !prefs_.isKey(key)) return false;
  out = prefs_.getUShort(key);
  return true;
}

bool NvsKeyValueStore::getU8(const char* key, uint8_t& out) {
  if (!open_ || !prefs_.isKey(key)) return false;
  out = prefs_.getUChar(key);
  return true;
}

bool NvsKeyValueStore::getString(const char* key, char* out, size_t capacity) {
  if (!open_ || !prefs_.isKey(key) || capacity == 0) return false;
  const size_t length = prefs_.getString(key, out, capacity);
  // getString devolve 0 se o valor não couber em capacity.
  return length > 0 && std::memchr(out, '\0', capacity) != nullptr;
}

bool NvsKeyValueStore::putU16(const char* key, uint16_t value) {
  return open_ && prefs_.putUShort(key, value) == sizeof(value);
}

bool NvsKeyValueStore::putU8(const char* key, uint8_t value) {
  return open_ && prefs_.putUChar(key, value) == sizeof(value);
}

bool NvsKeyValueStore::putString(const char* key, const char* value) {
  return open_ && prefs_.putString(key, value) == std::strlen(value);
}
