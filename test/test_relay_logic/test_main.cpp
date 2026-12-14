#include <unity.h>

#include <cstring>

#include "ilumina/RelayLogic.h"

using namespace ilumina;

namespace {

constexpr uint8_t L = 128;
uint8_t universe[kUniverseSize];

Config config(uint16_t address = 1, uint8_t channels = 4, uint8_t threshold = L) {
  Config c = factoryDefaults();
  c.address = address;
  c.channels = channels;
  c.threshold = threshold;
  return c;
}

// Envia o mesmo quadro (slot 1 = value) count vezes, 512 slots.
void sendSlot1(RelayLogic& logic, uint8_t value, int times = 1) {
  universe[0] = value;
  for (int i = 0; i < times; ++i) logic.onFrame(universe, kUniverseSize);
}

void fill(uint8_t value) { std::memset(universe, value, sizeof(universe)); }

void turnAllOn(RelayLogic& logic) {
  fill(255);
  logic.onFrame(universe, kUniverseSize);
  logic.onFrame(universe, kUniverseSize);
}

}  // namespace

void setUp() { fill(0); }
void tearDown() {}

void test_starts_all_open() {
  RelayLogic logic;
  for (uint8_t i = 0; i < kMaxOutputs; ++i) TEST_ASSERT_FALSE(logic.isOn(i));
}

void test_below_threshold_stays_open() {
  RelayLogic logic;
  sendSlot1(logic, L - 1, 5);
  TEST_ASSERT_FALSE(logic.isOn(0));
}

void test_threshold_closes_only_on_second_frame() {
  RelayLogic logic;
  sendSlot1(logic, L);
  TEST_ASSERT_FALSE(logic.isOn(0));
  sendSlot1(logic, L);
  TEST_ASSERT_TRUE(logic.isOn(0));
}

void test_below_threshold_opens_after_two_frames() {
  RelayLogic logic;
  sendSlot1(logic, L, 2);
  sendSlot1(logic, L - 1);
  TEST_ASSERT_TRUE(logic.isOn(0));
  sendSlot1(logic, L - 1);
  TEST_ASSERT_FALSE(logic.isOn(0));
}

void test_oscillation_on_threshold_never_switches() {
  RelayLogic logic;
  for (int i = 0; i < 20; ++i) {
    sendSlot1(logic, (i % 2 == 0) ? L : L - 1);
    TEST_ASSERT_FALSE(logic.isOn(0));
  }
}

void test_isolated_request_is_discarded() {
  RelayLogic logic;
  sendSlot1(logic, L);
  sendSlot1(logic, L - 1);
  sendSlot1(logic, L);
  TEST_ASSERT_FALSE(logic.isOn(0));  // pendência anterior foi descartada
  sendSlot1(logic, L);
  TEST_ASSERT_TRUE(logic.isOn(0));
}

void test_force_open_all_is_immediate_and_clears_pending() {
  RelayLogic logic;
  turnAllOn(logic);
  for (uint8_t i = 0; i < 4; ++i) TEST_ASSERT_TRUE(logic.isOn(i));
  logic.forceOpenAll();
  for (uint8_t i = 0; i < 4; ++i) TEST_ASSERT_FALSE(logic.isOn(i));

  // pendência descartada: um quadro antes e um depois não somam dois
  RelayLogic other;
  sendSlot1(other, L);
  other.forceOpenAll();
  sendSlot1(other, L);
  TEST_ASSERT_FALSE(other.isOn(0));
}

void test_short_universe_opens_missing_channels() {
  RelayLogic logic;
  turnAllOn(logic);
  fill(255);
  logic.onFrame(universe, 2);  // só slots 1 e 2
  TEST_ASSERT_TRUE(logic.isOn(0));
  TEST_ASSERT_TRUE(logic.isOn(1));
  TEST_ASSERT_FALSE(logic.isOn(2));
  TEST_ASSERT_FALSE(logic.isOn(3));
}

void test_reducing_channels_opens_removed_ones() {
  RelayLogic logic;
  turnAllOn(logic);
  logic.applyConfig(config(1, 2));
  TEST_ASSERT_TRUE(logic.isOn(0));
  TEST_ASSERT_TRUE(logic.isOn(1));
  TEST_ASSERT_FALSE(logic.isOn(2));
  TEST_ASSERT_FALSE(logic.isOn(3));
  fill(255);
  logic.onFrame(universe, kUniverseSize);
  logic.onFrame(universe, kUniverseSize);
  TEST_ASSERT_FALSE(logic.isOn(2));  // fora de N continua aberto
}

void test_channels_beyond_n_never_close() {
  RelayLogic logic;  // N = 4 de fábrica
  turnAllOn(logic);
  for (uint8_t i = 4; i < kMaxOutputs; ++i) TEST_ASSERT_FALSE(logic.isOn(i));
}

void test_address_100_reads_slots_100_to_103() {
  RelayLogic logic;
  logic.applyConfig(config(100, 4));
  universe[98] = 255;  // slot 99
  logic.onFrame(universe, kUniverseSize);
  logic.onFrame(universe, kUniverseSize);
  for (uint8_t i = 0; i < 4; ++i) TEST_ASSERT_FALSE(logic.isOn(i));
  universe[101] = 255;  // slot 102 -> canal 3
  logic.onFrame(universe, kUniverseSize);
  logic.onFrame(universe, kUniverseSize);
  TEST_ASSERT_TRUE(logic.isOn(2));
  TEST_ASSERT_FALSE(logic.isOn(0));
}

void test_changing_address_discards_pending() {
  RelayLogic logic;
  fill(255);
  logic.onFrame(universe, kUniverseSize);  // pendente no endereço 1
  logic.applyConfig(config(10, 4));
  logic.onFrame(universe, kUniverseSize);
  TEST_ASSERT_FALSE(logic.isOn(0));
  logic.onFrame(universe, kUniverseSize);
  TEST_ASSERT_TRUE(logic.isOn(0));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_starts_all_open);
  RUN_TEST(test_below_threshold_stays_open);
  RUN_TEST(test_threshold_closes_only_on_second_frame);
  RUN_TEST(test_below_threshold_opens_after_two_frames);
  RUN_TEST(test_oscillation_on_threshold_never_switches);
  RUN_TEST(test_isolated_request_is_discarded);
  RUN_TEST(test_force_open_all_is_immediate_and_clears_pending);
  RUN_TEST(test_short_universe_opens_missing_channels);
  RUN_TEST(test_reducing_channels_opens_removed_ones);
  RUN_TEST(test_channels_beyond_n_never_close);
  RUN_TEST(test_address_100_reads_slots_100_to_103);
  RUN_TEST(test_changing_address_discards_pending);
  return UNITY_END();
}
