#include <unity.h>

#include <cstring>
#include <vector>

#include "ilumina/Polarity.h"
#include "ilumina/RelayBank.h"

using namespace ilumina;

namespace {

struct Call {
  enum Kind { Write, SetOutput } kind;
  uint8_t gpio;
  Level level;
};

class FakeGpio : public IGpio {
 public:
  std::vector<Call> calls;
  Level levels[40] = {};
  bool isOutput[40] = {};

  void write(uint8_t gpio, Level level) override {
    calls.push_back({Call::Write, gpio, level});
    levels[gpio] = level;
  }
  void setOutput(uint8_t gpio) override {
    calls.push_back({Call::SetOutput, gpio, Level::Low});
    isOutput[gpio] = true;
  }
};

const OutputPin kPins[] = {
    {13, true}, {14, true}, {17, true}, {18, true},
    {19, true}, {21, true}, {22, true}, {23, false},  // última ativa em alto
};
constexpr uint8_t kPinCount = sizeof(kPins) / sizeof(kPins[0]);

uint8_t universe[kUniverseSize];

void closeAllActive(RelayLogic& logic) {
  std::memset(universe, 255, sizeof(universe));
  logic.onFrame(universe, kUniverseSize);
  logic.onFrame(universe, kUniverseSize);
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_polarity_off_levels() {
  TEST_ASSERT_TRUE(levelFor(false, true) == Level::High);
  TEST_ASSERT_TRUE(levelFor(true, true) == Level::Low);
  TEST_ASSERT_TRUE(levelFor(false, false) == Level::Low);
  TEST_ASSERT_TRUE(levelFor(true, false) == Level::High);
}

void test_begin_writes_off_level_before_set_output() {
  FakeGpio gpio;
  RelayBank bank(gpio, kPins, kPinCount);
  bank.begin();
  for (const OutputPin& pin : kPins) {
    int firstWrite = -1, firstOutput = -1;
    for (size_t i = 0; i < gpio.calls.size(); ++i) {
      const Call& c = gpio.calls[i];
      if (c.gpio != pin.gpio) continue;
      if (c.kind == Call::Write && firstWrite < 0) {
        firstWrite = static_cast<int>(i);
        TEST_ASSERT_TRUE(c.level == levelFor(false, pin.activeLow));
      }
      if (c.kind == Call::SetOutput && firstOutput < 0) firstOutput = static_cast<int>(i);
    }
    TEST_ASSERT_TRUE(firstWrite >= 0);
    TEST_ASSERT_TRUE(firstOutput >= 0);
    TEST_ASSERT_TRUE(firstWrite < firstOutput);
  }
}

void test_after_begin_all_pins_at_off_level() {
  FakeGpio gpio;
  RelayBank bank(gpio, kPins, kPinCount);
  bank.begin();
  for (uint8_t i = 0; i < kPinCount; ++i) {
    TEST_ASSERT_TRUE(gpio.isOutput[kPins[i].gpio]);
    TEST_ASSERT_TRUE(gpio.levels[kPins[i].gpio] == levelFor(false, kPins[i].activeLow));
    TEST_ASSERT_FALSE(bank.isOn(i));
  }
}

void test_apply_without_change_writes_nothing() {
  FakeGpio gpio;
  RelayBank bank(gpio, kPins, kPinCount);
  bank.begin();
  RelayLogic logic;
  gpio.calls.clear();
  bank.apply(logic);
  TEST_ASSERT_EQUAL_size_t(0, gpio.calls.size());
}

void test_apply_writes_only_changed_pins_with_polarity() {
  FakeGpio gpio;
  RelayBank bank(gpio, kPins, kPinCount);
  bank.begin();
  RelayLogic logic;
  Config c = factoryDefaults();
  c.channels = 8;
  logic.applyConfig(c);
  closeAllActive(logic);
  gpio.calls.clear();
  bank.apply(logic);
  TEST_ASSERT_EQUAL_size_t(kPinCount, gpio.calls.size());
  TEST_ASSERT_TRUE(gpio.levels[13] == Level::Low);   // ativo em baixo, ligado
  TEST_ASSERT_TRUE(gpio.levels[23] == Level::High);  // ativo em alto, ligado

  logic.forceOpenAll();
  gpio.calls.clear();
  bank.apply(logic);
  TEST_ASSERT_EQUAL_size_t(kPinCount, gpio.calls.size());
  TEST_ASSERT_TRUE(gpio.levels[13] == Level::High);
  TEST_ASSERT_TRUE(gpio.levels[23] == Level::Low);

  gpio.calls.clear();
  bank.apply(logic);
  TEST_ASSERT_EQUAL_size_t(0, gpio.calls.size());
}

void test_apply_before_begin_touches_no_pin() {
  FakeGpio gpio;
  RelayBank bank(gpio, kPins, kPinCount);
  RelayLogic logic;
  closeAllActive(logic);
  bank.apply(logic);
  TEST_ASSERT_EQUAL_size_t(0, gpio.calls.size());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_polarity_off_levels);
  RUN_TEST(test_begin_writes_off_level_before_set_output);
  RUN_TEST(test_after_begin_all_pins_at_off_level);
  RUN_TEST(test_apply_without_change_writes_nothing);
  RUN_TEST(test_apply_writes_only_changed_pins_with_polarity);
  RUN_TEST(test_apply_before_begin_touches_no_pin);
  return UNITY_END();
}
