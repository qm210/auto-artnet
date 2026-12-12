#include <unity.h>

#include <auto_artnet/Settings.h>

using namespace auto_artnet;

void setUp() {}
void tearDown() {}

void test_defaults_are_valid_and_target_air2dmx()
{
    const Settings s = defaultSettings();
    TEST_ASSERT_NULL(validateSettings(s));
    TEST_ASSERT_EQUAL_STRING("2.255.255.255", s.node.ip.toString().c_str());
    TEST_ASSERT_EQUAL(0, s.node.universe);
    TEST_ASSERT_EQUAL_STRING("RGBWAU", s.fixture.layout.c_str());
}

void test_round_trip()
{
    Settings s = defaultSettings();
    s.node.ip = Ipv4::of(192, 168, 0, 42);
    s.node.universe = 3;
    s.fixture = {"DRGBWAU-", 17, 2};
    s.startupColor = Color::rgbawu(1, 2, 3, 4, 5, 6);
    s.schedule[0].secondsOfDay = 6 * 3600 + 45 * 60;
    s.schedule[0].weekdays = 0x41;  // Sat + Sun
    s.schedule[0].fadeIndex = 1;
    s.schedule[0].enabled = true;

    const std::string json = settingsToJson(s);
    Settings back = defaultSettings();
    std::string error;
    TEST_ASSERT_TRUE_MESSAGE(settingsFromJson(json, back, error),
                             error.c_str());
    TEST_ASSERT_TRUE(back.node.ip == s.node.ip);
    TEST_ASSERT_EQUAL(3, back.node.universe);
    TEST_ASSERT_EQUAL_STRING("DRGBWAU-", back.fixture.layout.c_str());
    TEST_ASSERT_EQUAL(17, back.fixture.address);
    TEST_ASSERT_TRUE(back.startupColor == s.startupColor);
    TEST_ASSERT_EQUAL(2, back.fades.size());
    TEST_ASSERT_TRUE(back.fades[0].to == s.fades[0].to);
    TEST_ASSERT_EQUAL(s.fades[1].seconds, back.fades[1].seconds);
    TEST_ASSERT_EQUAL(6 * 3600 + 45 * 60, back.schedule[0].secondsOfDay);
    TEST_ASSERT_EQUAL_HEX8(0x41, back.schedule[0].weekdays);
    TEST_ASSERT_EQUAL(1, back.schedule[0].fadeIndex);
    TEST_ASSERT_TRUE(back.schedule[0].enabled);
}

void test_partial_update_keeps_other_fields()
{
    Settings s = defaultSettings();
    std::string error;
    TEST_ASSERT_TRUE(settingsFromJson(
        R"({"node":{"ip":"2.0.0.1"}})", s, error));
    TEST_ASSERT_EQUAL_STRING("2.0.0.1", s.node.ip.toString().c_str());
    TEST_ASSERT_EQUAL(2, s.fades.size());
}

void expectRejected(const char* json)
{
    Settings s = defaultSettings();
    const Settings before = s;
    std::string error;
    TEST_ASSERT_FALSE_MESSAGE(settingsFromJson(json, s, error), json);
    TEST_ASSERT_FALSE(error.empty());
    TEST_ASSERT_TRUE(s.node.ip == before.node.ip);  // unchanged
}

void test_rejects_invalid_input()
{
    expectRejected("not json");
    expectRejected("[1,2]");
    expectRejected(R"({"node":{"ip":"2.0.0"}})");
    expectRejected(R"({"node":{"ip":"0.0.0.0"}})");
    expectRejected(R"({"node":{"universe":40000}})");
    expectRejected(R"({"fixture":{"address":510}})");
    expectRejected(R"({"fixture":{"layout":"RGBQ"}})");
    expectRejected(R"({"fades":[{"name":"","seconds":3}]})");
    expectRejected(R"({"fades":[{"name":"x","seconds":-1}]})");
    expectRejected(R"({"schedule":[{"time":"25:00","fade":0}]})");
    expectRejected(R"({"schedule":[{"time":"07:00","fade":9}]})");
    // Removing all fades orphans the default schedule entry.
    expectRejected(R"({"fades":[]})");
}

void test_color_values_are_clamped()
{
    Settings s = defaultSettings();
    std::string error;
    TEST_ASSERT_TRUE(settingsFromJson(
        R"({"startupColor":{"r":300,"uv":-5}})", s, error));
    TEST_ASSERT_EQUAL(255, s.startupColor[Emitter::Red]);
    TEST_ASSERT_EQUAL(0, s.startupColor[Emitter::Uv]);
}

void test_time_of_day()
{
    uint32_t t = 0;
    TEST_ASSERT_TRUE(parseTimeOfDay("07:30", t));
    TEST_ASSERT_EQUAL(27000, t);
    TEST_ASSERT_TRUE(parseTimeOfDay("23:59:59", t));
    TEST_ASSERT_EQUAL(86399, t);
    TEST_ASSERT_FALSE(parseTimeOfDay("7", t));
    TEST_ASSERT_FALSE(parseTimeOfDay("12:60", t));
    TEST_ASSERT_FALSE(parseTimeOfDay(nullptr, t));
    TEST_ASSERT_EQUAL_STRING("07:30:00", formatTimeOfDay(27000).c_str());
}

int runTests()
{
    UNITY_BEGIN();
    RUN_TEST(test_defaults_are_valid_and_target_air2dmx);
    RUN_TEST(test_round_trip);
    RUN_TEST(test_partial_update_keeps_other_fields);
    RUN_TEST(test_rejects_invalid_input);
    RUN_TEST(test_color_values_are_clamped);
    RUN_TEST(test_time_of_day);
    return UNITY_END();
}

int main() { return runTests(); }
