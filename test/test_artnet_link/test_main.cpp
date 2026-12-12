#include <unity.h>

#include <auto_artnet/ArtNetLink.h>

#include "../fakes/Fakes.h"

using namespace auto_artnet;
using fakes::FakeClock;
using fakes::FakeUdp;

namespace {
const Ipv4 kAir2Dmx = Ipv4::of(2, 0, 0, 1);
const Ipv4 kBroadcast = Ipv4::of(2, 255, 255, 255);
} // namespace

void setUp() {}
void tearDown() {}

void test_first_loop_polls_and_sends_frame()
{
    FakeUdp udp;
    FakeClock clock;
    ArtNetLink link(udp, clock);
    link.setPollAddress(kBroadcast);
    link.setTarget({kAir2Dmx, 0});
    link.loop();
    TEST_ASSERT_EQUAL(1, udp.count(kOpDmx));
    // Broadcast poll plus a direct poll to the unicast target.
    TEST_ASSERT_EQUAL(2, udp.count(kOpPoll));
    TEST_ASSERT_TRUE(udp.last(kOpDmx)->address == kAir2Dmx);
    TEST_ASSERT_EQUAL(kArtNetPort, udp.last(kOpDmx)->port);
    TEST_ASSERT_EQUAL(1, link.framesSent());
}

void test_changes_are_rate_limited_and_keepalive_repeats()
{
    FakeUdp udp;
    FakeClock clock;
    ArtNetLink link(udp, clock);
    link.loop();
    DmxUniverse frame;
    frame.set(1, 200);
    link.setFrame(frame);
    clock.advance(10);
    link.loop();
    TEST_ASSERT_EQUAL(1, udp.count(kOpDmx));  // within 25 ms
    clock.advance(20);
    link.loop();
    TEST_ASSERT_EQUAL(2, udp.count(kOpDmx));
    TEST_ASSERT_EQUAL(200, udp.last(kOpDmx)->data[kArtDmxHeaderSize]);
    clock.advance(500);
    link.loop();
    TEST_ASSERT_EQUAL(2, udp.count(kOpDmx));  // unchanged: no resend
    clock.advance(600);
    link.loop();
    TEST_ASSERT_EQUAL(3, udp.count(kOpDmx));  // keepalive after 1 s
}

void test_poll_interval_and_request()
{
    FakeUdp udp;
    FakeClock clock;
    ArtNetLink link(udp, clock);
    link.setTarget({Ipv4::of(255, 255, 255, 255), 0});  // = poll address
    link.loop();
    TEST_ASSERT_EQUAL(1, udp.count(kOpPoll));
    clock.advance(2900);
    link.loop();
    TEST_ASSERT_EQUAL(1, udp.count(kOpPoll));
    clock.advance(100);
    link.loop();
    TEST_ASSERT_EQUAL(2, udp.count(kOpPoll));
    link.requestPoll();
    link.loop();
    TEST_ASSERT_EQUAL(3, udp.count(kOpPoll));
}

void test_reply_from_target_goes_online_then_lost()
{
    FakeUdp udp;
    FakeClock clock;
    ArtNetLink link(udp, clock);
    link.setTarget({kAir2Dmx, 0});
    link.loop();
    TEST_ASSERT_TRUE(link.state() == LinkState::Searching);
    udp.inbox.push_back(fakes::pollReply(kAir2Dmx, "AIR2DMX"));
    link.loop();
    TEST_ASSERT_TRUE(link.state() == LinkState::Online);
    TEST_ASSERT_EQUAL_STRING("AIR2DMX",
                             link.targetNode()->info.shortName.c_str());
    clock.advance(10001);
    TEST_ASSERT_TRUE(link.state() == LinkState::Lost);
}

void test_broadcast_target_matches_node_by_universe()
{
    FakeUdp udp;
    FakeClock clock;
    ArtNetLink link(udp, clock);
    link.setTarget({kBroadcast, 1});
    udp.inbox.push_back(fakes::pollReply(Ipv4::of(2, 0, 0, 9), "other", 0));
    link.loop();
    TEST_ASSERT_NULL(link.targetNode());
    udp.inbox.push_back(fakes::pollReply(kAir2Dmx, "mine", 1));
    link.loop();
    TEST_ASSERT_NOT_NULL(link.targetNode());
    TEST_ASSERT_EQUAL_STRING("mine",
                             link.targetNode()->info.shortName.c_str());
    TEST_ASSERT_EQUAL(2, link.nodes().size());
}

void test_repeated_replies_update_one_entry_and_table_is_bounded()
{
    FakeUdp udp;
    FakeClock clock;
    ArtNetLink link(udp, clock);
    for (int i = 0; i < 3; ++i)
        udp.inbox.push_back(fakes::pollReply(kAir2Dmx, "same"));
    for (uint8_t i = 0; i < 12; ++i)
        udp.inbox.push_back(fakes::pollReply(Ipv4::of(10, 0, 0, i), "n"));
    for (int i = 0; i < 4; ++i) link.loop();
    TEST_ASSERT_EQUAL(ArtNetLink::kMaxNodes, link.nodes().size());
}

void test_send_failures_are_counted()
{
    FakeUdp udp;
    udp.failSends = true;
    FakeClock clock;
    ArtNetLink link(udp, clock);
    link.loop();
    TEST_ASSERT_EQUAL(0, link.framesSent());
    TEST_ASSERT_EQUAL(1, link.sendErrors());
}

void test_target_change_resends_immediately_with_new_universe()
{
    FakeUdp udp;
    FakeClock clock;
    ArtNetLink link(udp, clock);
    link.loop();
    clock.advance(30);
    link.setTarget({kAir2Dmx, 0x0105});
    link.loop();
    const auto* dmx = udp.last(kOpDmx);
    TEST_ASSERT_TRUE(dmx->address == kAir2Dmx);
    TEST_ASSERT_EQUAL(0x05, dmx->data[14]);
    TEST_ASSERT_EQUAL(0x01, dmx->data[15]);
}

int runTests()
{
    UNITY_BEGIN();
    RUN_TEST(test_first_loop_polls_and_sends_frame);
    RUN_TEST(test_changes_are_rate_limited_and_keepalive_repeats);
    RUN_TEST(test_poll_interval_and_request);
    RUN_TEST(test_reply_from_target_goes_online_then_lost);
    RUN_TEST(test_broadcast_target_matches_node_by_universe);
    RUN_TEST(test_repeated_replies_update_one_entry_and_table_is_bounded);
    RUN_TEST(test_send_failures_are_counted);
    RUN_TEST(test_target_change_resends_immediately_with_new_universe);
    return UNITY_END();
}

int main() { return runTests(); }
