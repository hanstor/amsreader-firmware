/**
 * @copyright Utilitech AS 2023-2026
 * License: Fair Source
 */

#include <unity.h>

#include "RawMqttHandler.h"
#include "Uptime.h"

// The parts of AmsMqttHandler that need a network
bool AmsMqttHandler::connected() { return true; }
bool AmsMqttHandler::loop() { return true; }
bool AmsMqttHandler::handleCommand(String&, String&) { return false; }
void AmsMqttHandler::beginBatch() {
    TEST_ASSERT_FALSE(batchOpen);
    batchOpen = true;
}
void AmsMqttHandler::endBatch() {
    TEST_ASSERT_TRUE(batchOpen);
    batchOpen = false;
}
uint64_t millis64() { return 100000; }

class Meter : public AmsData {
public:
    Meter(uint8_t type, const char* id = "6970631400000000") {
        listType = type;
        strcpy(meterId, id);
        strcpy(meterModel, "MA304H3E");
        activeImportPower = 1234;
        activeImportCounter = 1000.5;
        lastUpdateMillis = 1;
    }
    void markStale() { counterStale = true; }
};

static EnergyAccounting ea;
static PriceService ps;
static HwTools hw;

static void publish(Meter& data, Meter& previous, uint8_t format = 2) {
    MqttConfig config = {};
    strcpy(config.publishTopic, "ams");
    config.payloadFormat = format;
    RawMqttHandler handler(config, NULL, NULL, NULL);
    TEST_ASSERT_TRUE(handler.publish(&data, &previous, &ea, &ps));
}

static std::vector<Message> sentTo(const char* topic) {
    std::vector<Message> found;
    for(auto& m : messages) if(m.topic == topic) found.push_back(m);
    return found;
}

static void assertAllBatched() {
    TEST_ASSERT_GREATER_THAN(0, messages.size());
    for(auto& m : messages) TEST_ASSERT_TRUE_MESSAGE(m.batched, m.topic.c_str());
    TEST_ASSERT_FALSE(batchOpen);
}

void setUp(void) {
    messages.clear();
    batchOpen = false;
}

void tearDown(void) {}

static void assertIdentitySentOnce(bool retained) {
    auto id = sentTo("ams/meter/id");
    auto type = sentTo("ams/meter/type");
    TEST_ASSERT_EQUAL(1, id.size());
    TEST_ASSERT_EQUAL(1, type.size());
    TEST_ASSERT_EQUAL_STRING("6970631400000000", id[0].payload.c_str());
    TEST_ASSERT_EQUAL_STRING("MA304H3E", type[0].payload.c_str());
    TEST_ASSERT_EQUAL(retained, id[0].retained);
    TEST_ASSERT_EQUAL(retained, type[0].retained);
}

static void test_list3_sends_id_and_type_once_and_retained(void) {
    Meter data(3), previous(3);
    publish(data, previous);
    assertIdentitySentOnce(true);
}

static void test_list2_still_sends_id_and_type(void) {
    Meter data(2), previous(2);
    publish(data, previous);
    assertIdentitySentOnce(false);
}

// A stale counter skips List 3, so List 2 has to send them
static void test_stale_list3_still_sends_id_and_type(void) {
    Meter data(3), previous(3);
    data.markStale();
    publish(data, previous);
    TEST_ASSERT_EQUAL(0, sentTo("ams/meter/clock").size());
    assertIdentitySentOnce(false);
}

static void test_minimal_format_sends_changed_id_once(void) {
    Meter data(3), previous(3, "1");
    publish(data, previous, 1);
    assertIdentitySentOnce(true);
}

static void test_no_topic_is_sent_twice(void) {
    Meter data(3), previous(3);
    publish(data, previous);
    for(auto& m : messages) TEST_ASSERT_EQUAL_MESSAGE(1, sentTo(m.topic.c_str()).size(), m.topic.c_str());
}

static void test_readings_are_sent_as_a_batch(void) {
    Meter data(3), previous(3);
    publish(data, previous);
    assertAllBatched();
}

static void test_prices_and_system_are_sent_as_a_batch(void) {
    MqttConfig config = {};
    strcpy(config.publishTopic, "ams");
    config.payloadFormat = 2;
    RawMqttHandler handler(config, NULL, NULL, NULL);
    TEST_ASSERT_TRUE(handler.publishPrices(&ps));
    assertAllBatched();
    messages.clear();
    TEST_ASSERT_TRUE(handler.publishSystem(&hw, &ps, &ea));
    assertAllBatched();
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_list3_sends_id_and_type_once_and_retained);
    RUN_TEST(test_list2_still_sends_id_and_type);
    RUN_TEST(test_stale_list3_still_sends_id_and_type);
    RUN_TEST(test_minimal_format_sends_changed_id_once);
    RUN_TEST(test_no_topic_is_sent_twice);
    RUN_TEST(test_readings_are_sent_as_a_batch);
    RUN_TEST(test_prices_and_system_are_sent_as_a_batch);
    return UNITY_END();
}
