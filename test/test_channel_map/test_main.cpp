#include <unity.h>

#include "ilumina/ChannelMap.h"

using namespace ilumina;

void setUp() {}
void tearDown() {}

void test_address_100_maps_slots_100_to_103() {
  TEST_ASSERT_EQUAL_UINT16(100, slotForChannel(100, 1));
  TEST_ASSERT_EQUAL_UINT16(101, slotForChannel(100, 2));
  TEST_ASSERT_EQUAL_UINT16(102, slotForChannel(100, 3));
  TEST_ASSERT_EQUAL_UINT16(103, slotForChannel(100, 4));
}

void test_slot_99_commands_no_channel() {
  TEST_ASSERT_EQUAL_UINT8(0, channelForSlot(100, 4, 99));
  TEST_ASSERT_EQUAL_UINT8(1, channelForSlot(100, 4, 100));
  TEST_ASSERT_EQUAL_UINT8(4, channelForSlot(100, 4, 103));
  TEST_ASSERT_EQUAL_UINT8(0, channelForSlot(100, 4, 104));
}

void test_address_509_last_channel_reads_slot_512() {
  TEST_ASSERT_EQUAL_UINT16(512, slotForChannel(509, 4));
  TEST_ASSERT_EQUAL_UINT8(4, channelForSlot(509, 4, 512));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_address_100_maps_slots_100_to_103);
  RUN_TEST(test_slot_99_commands_no_channel);
  RUN_TEST(test_address_509_last_channel_reads_slot_512);
  return UNITY_END();
}
