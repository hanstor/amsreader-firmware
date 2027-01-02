/**
 * @copyright Utilitech AS 2023-2026
 * License: Fair Source
 */

#include <unity.h>

#include <string>
#include <vector>

#include "WriteBatch.h"

static std::vector<std::string> writes;
static bool linkUp;

static size_t send(const uint8_t* buf, size_t size) {
    if(!linkUp) return 0;
    writes.push_back(std::string((const char*) buf, size));
    return size;
}

static size_t put(WriteBatch<8>& batch, const char* data) {
    return batch.write((const uint8_t*) data, strlen(data), send);
}

static std::string stream() {
    std::string all;
    for(auto& w : writes) all += w;
    return all;
}

void setUp(void) {
    writes.clear();
    linkUp = true;
}

void tearDown(void) {}

static void test_writes_go_straight_through_outside_a_batch(void) {
    WriteBatch<8> batch;
    TEST_ASSERT_EQUAL(2, put(batch, "ab"));
    TEST_ASSERT_EQUAL(2, put(batch, "cd"));
    TEST_ASSERT_EQUAL(2, writes.size());
}

static void test_small_writes_are_sent_as_one(void) {
    WriteBatch<8> batch;
    batch.begin();
    TEST_ASSERT_EQUAL(2, put(batch, "ab"));
    TEST_ASSERT_EQUAL(3, put(batch, "cde"));
    TEST_ASSERT_EQUAL(0, writes.size());
    TEST_ASSERT_TRUE(batch.end(send));
    TEST_ASSERT_EQUAL(1, writes.size());
    TEST_ASSERT_EQUAL_STRING("abcde", writes[0].c_str());
}

// Full segments go out as the buffer fills, and nothing is lost or reordered
static void test_full_buffer_is_sent_and_order_is_kept(void) {
    WriteBatch<8> batch;
    batch.begin();
    put(batch, "abcde");
    put(batch, "fghij");
    TEST_ASSERT_EQUAL(1, writes.size());
    TEST_ASSERT_EQUAL_STRING("abcdefgh", writes[0].c_str());
    put(batch, "klmnopqrstuvwxyz0123456789");
    TEST_ASSERT_TRUE(batch.end(send));
    TEST_ASSERT_EQUAL_STRING("abcdefghijklmnopqrstuvwxyz0123456789", stream().c_str());
    for(size_t i = 0; i + 1 < writes.size(); i++) TEST_ASSERT_EQUAL(8, writes[i].size());
}

static void test_empty_batch_sends_nothing(void) {
    WriteBatch<8> batch;
    batch.begin();
    TEST_ASSERT_TRUE(batch.end(send));
    TEST_ASSERT_EQUAL(0, writes.size());
}

static void test_batch_ends(void) {
    WriteBatch<8> batch;
    batch.begin();
    put(batch, "ab");
    batch.end(send);
    put(batch, "cd");
    TEST_ASSERT_EQUAL(2, writes.size());
}

static void test_failed_send_is_reported_when_the_buffer_fills(void) {
    WriteBatch<8> batch;
    batch.begin();
    linkUp = false;
    TEST_ASSERT_EQUAL(5, put(batch, "abcde"));
    TEST_ASSERT_LESS_THAN(5, put(batch, "fghij"));
}

static void test_failed_send_is_reported_at_the_end(void) {
    WriteBatch<8> batch;
    batch.begin();
    put(batch, "abcde");
    linkUp = false;
    TEST_ASSERT_FALSE(batch.end(send));
}

// Half a packet from the old connection must not start the next one
static void test_failed_data_is_not_sent_later(void) {
    WriteBatch<8> batch;
    batch.begin();
    put(batch, "abcde");
    linkUp = false;
    batch.end(send);
    linkUp = true;
    batch.begin();
    put(batch, "xy");
    TEST_ASSERT_TRUE(batch.end(send));
    TEST_ASSERT_EQUAL_STRING("xy", stream().c_str());
}

static void test_discard_drops_buffered_data(void) {
    WriteBatch<8> batch;
    batch.begin();
    put(batch, "abc");
    batch.discard();
    TEST_ASSERT_TRUE(batch.end(send));
    TEST_ASSERT_EQUAL(0, writes.size());
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_writes_go_straight_through_outside_a_batch);
    RUN_TEST(test_small_writes_are_sent_as_one);
    RUN_TEST(test_full_buffer_is_sent_and_order_is_kept);
    RUN_TEST(test_empty_batch_sends_nothing);
    RUN_TEST(test_batch_ends);
    RUN_TEST(test_failed_send_is_reported_when_the_buffer_fills);
    RUN_TEST(test_failed_send_is_reported_at_the_end);
    RUN_TEST(test_failed_data_is_not_sent_later);
    RUN_TEST(test_discard_drops_buffered_data);
    return UNITY_END();
}
