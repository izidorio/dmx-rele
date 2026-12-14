#include <unity.h>

#include <cstring>
#include <map>
#include <string>

#include "ilumina/Config.h"
#include "ilumina/ConfigStore.h"

using namespace ilumina;

namespace {

class FakeStore : public IKeyValueStore {
 public:
  std::map<std::string, uint16_t> u16;
  std::map<std::string, uint8_t> u8;
  std::map<std::string, std::string> str;
  bool failReads = false;
  bool failWrites = false;
  int writes = 0;

  bool getU16(const char* key, uint16_t& out) override {
    auto it = u16.find(key);
    if (failReads || it == u16.end()) return false;
    out = it->second;
    return true;
  }
  bool getU8(const char* key, uint8_t& out) override {
    auto it = u8.find(key);
    if (failReads || it == u8.end()) return false;
    out = it->second;
    return true;
  }
  bool getString(const char* key, char* out, size_t capacity) override {
    auto it = str.find(key);
    if (failReads || it == str.end() || it->second.size() + 1 > capacity) return false;
    std::memcpy(out, it->second.c_str(), it->second.size() + 1);
    return true;
  }
  bool putU16(const char* key, uint16_t value) override {
    ++writes;
    if (failWrites) return false;
    u16[key] = value;
    return true;
  }
  bool putU8(const char* key, uint8_t value) override {
    ++writes;
    if (failWrites) return false;
    u8[key] = value;
    return true;
  }
  bool putString(const char* key, const char* value) override {
    ++writes;
    if (failWrites) return false;
    str[key] = value;
    return true;
  }
};

Config withAddress(uint16_t address, uint8_t channels = 4) {
  Config c = factoryDefaults();
  c.address = address;
  c.channels = channels;
  return c;
}

}  // namespace

void setUp() {}
void tearDown() {}

// --- padrão de fábrica e faixas ---

void test_factory_defaults() {
  const Config c = factoryDefaults();
  TEST_ASSERT_EQUAL_UINT16(1, c.address);
  TEST_ASSERT_EQUAL_UINT8(4, c.channels);
  TEST_ASSERT_EQUAL_UINT8(128, c.threshold);
  TEST_ASSERT_EQUAL_STRING("ilumina123", c.password);
  TEST_ASSERT_TRUE(validate(c) == ConfigError::None);
}

void test_address_509_accepted_with_4_channels() {
  TEST_ASSERT_TRUE(validate(withAddress(509)) == ConfigError::None);
}

void test_address_510_rejected_with_4_channels() {
  TEST_ASSERT_TRUE(validate(withAddress(510)) == ConfigError::AddressOutOfRange);
}

void test_address_zero_rejected() {
  TEST_ASSERT_TRUE(validate(withAddress(0)) == ConfigError::AddressOutOfRange);
}

void test_channels_zero_rejected() {
  TEST_ASSERT_TRUE(validate(withAddress(1, 0)) == ConfigError::ChannelsOutOfRange);
}

void test_channels_nine_rejected_with_map_of_eight() {
  TEST_ASSERT_TRUE(validate(withAddress(1, 9)) == ConfigError::ChannelsOutOfRange);
  TEST_ASSERT_TRUE(validate(withAddress(1, 8)) == ConfigError::None);
}

void test_threshold_zero_rejected() {
  Config c = factoryDefaults();
  c.threshold = 0;
  TEST_ASSERT_TRUE(validate(c) == ConfigError::ThresholdOutOfRange);
}

void test_threshold_255_accepted() {
  Config c = factoryDefaults();
  c.threshold = 255;
  TEST_ASSERT_TRUE(validate(c) == ConfigError::None);
}

void test_password_seven_chars_rejected() {
  Config c = factoryDefaults();
  TEST_ASSERT_TRUE(setPassword(c, "1234567"));
  TEST_ASSERT_TRUE(validate(c) == ConfigError::PasswordLength);
  TEST_ASSERT_TRUE(setPassword(c, "12345678"));
  TEST_ASSERT_TRUE(validate(c) == ConfigError::None);
}

void test_password_longer_than_63_does_not_fit() {
  Config c = factoryDefaults();
  const std::string tooLong(64, 'x');
  TEST_ASSERT_FALSE(setPassword(c, tooLong.c_str()));
  TEST_ASSERT_EQUAL_STRING("ilumina123", c.password);
  TEST_ASSERT_TRUE(setPassword(c, std::string(63, 'x').c_str()));
  TEST_ASSERT_TRUE(validate(c) == ConfigError::None);
}

// --- ConfigStore ---

void test_load_without_keys_returns_defaults() {
  FakeStore store;
  ConfigStore configStore(store);
  TEST_ASSERT_TRUE(configStore.load() == factoryDefaults());
}

void test_load_with_read_failure_returns_defaults() {
  FakeStore store;
  ConfigStore configStore(store);
  TEST_ASSERT_TRUE(configStore.save(withAddress(100, 2)) == ConfigError::None);
  store.failReads = true;
  TEST_ASSERT_TRUE(configStore.load() == factoryDefaults());
}

void test_load_with_invalid_stored_address_returns_defaults() {
  FakeStore store;
  ConfigStore configStore(store);
  TEST_ASSERT_TRUE(configStore.save(factoryDefaults()) == ConfigError::None);
  store.u16["addr"] = 600;
  TEST_ASSERT_TRUE(configStore.load() == factoryDefaults());
}

void test_invalid_save_does_not_touch_storage() {
  FakeStore store;
  ConfigStore configStore(store);
  TEST_ASSERT_TRUE(configStore.save(withAddress(510)) == ConfigError::AddressOutOfRange);
  TEST_ASSERT_EQUAL_INT(0, store.writes);
}

void test_valid_save_then_load_round_trips() {
  FakeStore store;
  ConfigStore configStore(store);
  Config c = withAddress(100, 2);
  c.threshold = 200;
  TEST_ASSERT_TRUE(setPassword(c, "palco-seguro"));
  TEST_ASSERT_TRUE(configStore.save(c) == ConfigError::None);
  TEST_ASSERT_TRUE(configStore.load() == c);
}

void test_save_reports_storage_failure() {
  FakeStore store;
  store.failWrites = true;
  ConfigStore configStore(store);
  TEST_ASSERT_TRUE(configStore.save(factoryDefaults()) == ConfigError::StorageFailure);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_factory_defaults);
  RUN_TEST(test_address_509_accepted_with_4_channels);
  RUN_TEST(test_address_510_rejected_with_4_channels);
  RUN_TEST(test_address_zero_rejected);
  RUN_TEST(test_channels_zero_rejected);
  RUN_TEST(test_channels_nine_rejected_with_map_of_eight);
  RUN_TEST(test_threshold_zero_rejected);
  RUN_TEST(test_threshold_255_accepted);
  RUN_TEST(test_password_seven_chars_rejected);
  RUN_TEST(test_password_longer_than_63_does_not_fit);
  RUN_TEST(test_load_without_keys_returns_defaults);
  RUN_TEST(test_load_with_read_failure_returns_defaults);
  RUN_TEST(test_load_with_invalid_stored_address_returns_defaults);
  RUN_TEST(test_invalid_save_does_not_touch_storage);
  RUN_TEST(test_valid_save_then_load_round_trips);
  RUN_TEST(test_save_reports_storage_failure);
  return UNITY_END();
}
