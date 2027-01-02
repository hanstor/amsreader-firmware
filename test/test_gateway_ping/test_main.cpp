/**
 * @copyright Utilitech AS 2023-2026
 * License: Fair Source
 */

#include <unity.h>

#include "GatewayPing.h"

void setUp(void) {
    openSessions = 0;
}

void tearDown(void) {}

static void probe(std::vector<bool> answers, bool expectReply, uint32_t expectSent) {
    GatewayPing gatewayPing;
    bool replied = !expectReply;
    TEST_ASSERT_TRUE(gatewayPing.start(IPAddress(0x0100A8C0)));
    TEST_ASSERT_FALSE(gatewayPing.finished(replied));
    runPing(answers);
    TEST_ASSERT_TRUE(gatewayPing.finished(replied));
    TEST_ASSERT_EQUAL(expectReply, replied);
    TEST_ASSERT_EQUAL(expectSent, ping.sent);
    TEST_ASSERT_EQUAL(0, openSessions);
}

static void test_stops_after_the_first_answer(void) {
    probe({ true, true, true }, true, 1);
}

static void test_tries_again_without_an_answer(void) {
    probe({ false, true, true }, true, 2);
    probe({ false, false, true }, true, 3);
}

static void test_reports_no_answer_after_all_attempts(void) {
    probe({ false, false, false }, false, GATEWAY_PING_COUNT);
}

static void test_can_probe_again(void) {
    GatewayPing gatewayPing;
    bool replied;
    for(int i = 0; i < 3; i++) {
        TEST_ASSERT_TRUE(gatewayPing.start(IPAddress(1)));
        TEST_ASSERT_FALSE(gatewayPing.start(IPAddress(1)));
        runPing({ true });
        TEST_ASSERT_TRUE(gatewayPing.finished(replied));
        TEST_ASSERT_FALSE(gatewayPing.finished(replied));
    }
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_stops_after_the_first_answer);
    RUN_TEST(test_tries_again_without_an_answer);
    RUN_TEST(test_reports_no_answer_after_all_attempts);
    RUN_TEST(test_can_probe_again);
    return UNITY_END();
}
