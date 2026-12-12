#include <unity.h>

#include <auto_artnet/ArtNetProtocol.h>

#include "../fakes/Fakes.h"

using namespace auto_artnet;

void setUp() {}
void tearDown() {}

void test_art_dmx_header_and_data()
{
    uint8_t slots[512] = {};
    slots[0] = 10;
    slots[511] = 99;
    uint8_t out[kArtDmxMaxSize];
    const auto n = encodeArtDmx(out, sizeof out, 0x0123, 7, slots, 512);
    TEST_ASSERT_EQUAL(530, n);
    TEST_ASSERT_EQUAL_STRING("Art-Net", reinterpret_cast<char*>(out));
    TEST_ASSERT_EQUAL_HEX16(kOpDmx, artNetOpCode(out, n));
    TEST_ASSERT_EQUAL(14, out[11]);    // protocol version
    TEST_ASSERT_EQUAL(7, out[12]);     // sequence
    TEST_ASSERT_EQUAL(0x23, out[14]);  // SubUni
    TEST_ASSERT_EQUAL(0x01, out[15]);  // Net
    TEST_ASSERT_EQUAL(2, out[16]);     // length 512, big endian
    TEST_ASSERT_EQUAL(0, out[17]);
    TEST_ASSERT_EQUAL(10, out[18]);
    TEST_ASSERT_EQUAL(99, out[529]);
}

void test_art_dmx_pads_odd_length_and_checks_capacity()
{
    const uint8_t slots[3] = {1, 2, 3};
    uint8_t out[64];
    TEST_ASSERT_EQUAL(22, encodeArtDmx(out, sizeof out, 0, 1, slots, 3));
    TEST_ASSERT_EQUAL(4, out[17]);
    TEST_ASSERT_EQUAL(0, out[21]);
    TEST_ASSERT_EQUAL(0, encodeArtDmx(out, 20, 0, 1, slots, 3));
}

void test_art_poll()
{
    uint8_t out[32];
    TEST_ASSERT_EQUAL(kArtPollSize, encodeArtPoll(out, sizeof out));
    TEST_ASSERT_EQUAL_HEX16(kOpPoll, artNetOpCode(out, kArtPollSize));
    TEST_ASSERT_EQUAL(0, encodeArtPoll(out, 10));
}

void test_parse_poll_reply()
{
    const auto d = fakes::pollReply(Ipv4::of(2, 0, 0, 1), "AIR2DMX", 3);
    ArtNetNode node;
    TEST_ASSERT_TRUE(parseArtPollReply(d.data.data(), d.data.size(), node));
    TEST_ASSERT_TRUE(node.ip == Ipv4::of(2, 0, 0, 1));
    TEST_ASSERT_EQUAL_STRING("AIR2DMX", node.shortName.c_str());
    TEST_ASSERT_EQUAL_STRING("Long name", node.longName.c_str());
    TEST_ASSERT_EQUAL_STRING("#0001 [0001] OK", node.report.c_str());
    TEST_ASSERT_EQUAL_HEX16(0x0102, node.firmware);
    TEST_ASSERT_EQUAL(1, node.outputs.size());
    TEST_ASSERT_EQUAL(3, node.outputs[0]);
    TEST_ASSERT_TRUE(node.hasMac);
    TEST_ASSERT_EQUAL_HEX8(0xAA, node.mac[0]);
}

void test_parse_poll_reply_net_and_subnet_form_port_address()
{
    auto d = fakes::pollReply(Ipv4::of(10, 0, 0, 7), "node", 5);
    d.data[18] = 1;  // Net
    d.data[19] = 2;  // Sub-Net
    ArtNetNode node;
    TEST_ASSERT_TRUE(parseArtPollReply(d.data.data(), d.data.size(), node));
    TEST_ASSERT_EQUAL_HEX16(0x0125, node.outputs[0]);
}

void test_rejects_other_packets_and_short_replies()
{
    ArtNetNode node;
    uint8_t poll[kArtPollSize];
    encodeArtPoll(poll, sizeof poll);
    TEST_ASSERT_FALSE(parseArtPollReply(poll, sizeof poll, node));
    const auto shortReply =
        fakes::pollReply(Ipv4::of(1, 2, 3, 4), "x", 0, 150);
    TEST_ASSERT_FALSE(parseArtPollReply(shortReply.data.data(),
                                        shortReply.data.size(), node));
    const uint8_t junk[20] = {'H', 'T', 'T', 'P'};
    TEST_ASSERT_EQUAL(0, artNetOpCode(junk, sizeof junk));
}

void test_old_reply_without_mac_is_accepted()
{
    const auto d = fakes::pollReply(Ipv4::of(1, 2, 3, 4), "old", 0, 200);
    ArtNetNode node;
    TEST_ASSERT_TRUE(parseArtPollReply(d.data.data(), d.data.size(), node));
    TEST_ASSERT_FALSE(node.hasMac);
}

void test_ipv4_parse_and_format()
{
    Ipv4 ip;
    TEST_ASSERT_TRUE(Ipv4::parse("2.255.255.255", ip));
    TEST_ASSERT_EQUAL_STRING("2.255.255.255", ip.toString().c_str());
    TEST_ASSERT_FALSE(Ipv4::parse("256.1.1.1", ip));
    TEST_ASSERT_FALSE(Ipv4::parse("1.2.3", ip));
    TEST_ASSERT_FALSE(Ipv4::parse("1.2.3.4 ", ip));
}

int runTests()
{
    UNITY_BEGIN();
    RUN_TEST(test_art_dmx_header_and_data);
    RUN_TEST(test_art_dmx_pads_odd_length_and_checks_capacity);
    RUN_TEST(test_art_poll);
    RUN_TEST(test_parse_poll_reply);
    RUN_TEST(test_parse_poll_reply_net_and_subnet_form_port_address);
    RUN_TEST(test_rejects_other_packets_and_short_replies);
    RUN_TEST(test_old_reply_without_mac_is_accepted);
    RUN_TEST(test_ipv4_parse_and_format);
    return UNITY_END();
}

int main() { return runTests(); }
