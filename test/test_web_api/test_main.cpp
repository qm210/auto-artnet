// The whole shared App driven through its HTTP API, with fake I/O.

#include <unity.h>

#include <ArduinoJson.h>

#include <auto_artnet/App.h>

#include "../fakes/Fakes.h"

using namespace auto_artnet;

namespace {

struct Rig {
    fakes::FakeUdp udp;
    fakes::FakeClock clock;
    fakes::MemoryStore store;
    fakes::FakeHost host;
    App app{udp, clock, store, host};

    Rig() { app.begin(); }

    HttpResponse call(const char* method, const char* path,
                      const char* body = "")
    {
        return app.handleHttp({method, path, body});
    }

    JsonDocument state()
    {
        JsonDocument doc;
        deserializeJson(doc, call("GET", "/api/state").body);
        return doc;
    }

    // DMX value of `address` in the last ArtDmx packet.
    uint8_t sentSlot(uint16_t address)
    {
        const auto* dmx = udp.last(kOpDmx);
        return dmx ? dmx->data[kArtDmxHeaderSize + address - 1] : 0;
    }
};

} // namespace

void setUp() {}
void tearDown() {}

void test_serves_page_and_unknown_routes()
{
    Rig rig;
    const auto page = rig.call("GET", "/");
    TEST_ASSERT_EQUAL(200, page.status);
    TEST_ASSERT_EQUAL_STRING("text/html; charset=utf-8", page.contentType);
    TEST_ASSERT_NOT_NULL(std::strstr(page.data(), "<title>auto-artnet"));
    TEST_ASSERT_EQUAL(404, rig.call("GET", "/nope").status);
    TEST_ASSERT_EQUAL(405, rig.call("POST", "/").status);
}

void test_state_reports_link_and_nodes()
{
    Rig rig;
    rig.app.loop();
    auto s = rig.state();
    TEST_ASSERT_EQUAL_STRING("searching", s["link"]["state"]);
    TEST_ASSERT_EQUAL_STRING("2.255.255.255", s["link"]["target"]);
    TEST_ASSERT_EQUAL_STRING("test", s["host"]["platform"]);
    TEST_ASSERT_TRUE(s["clock"]["synced"].as<bool>());

    rig.udp.inbox.push_back(
        fakes::pollReply(Ipv4::of(2, 0, 0, 1), "AIR2DMX", 0));
    rig.app.loop();
    s = rig.state();
    TEST_ASSERT_EQUAL_STRING("online", s["link"]["state"]);
    TEST_ASSERT_EQUAL_STRING("AIR2DMX", s["link"]["node"]["shortName"]);
    TEST_ASSERT_EQUAL_STRING("AA:BB:CC:01:02:03", s["nodes"][0]["mac"]);
    TEST_ASSERT_EQUAL(0, s["nodes"][0]["universes"][0]);
}

void test_poll_goes_to_host_broadcast()
{
    Rig rig;
    rig.app.loop();
    bool found = false;
    for (const auto& d : rig.udp.sent)
        found |= d.opCode() == kOpPoll &&
                 d.address == Ipv4::of(10, 0, 0, 255);
    TEST_ASSERT_TRUE(found);
}

void test_post_color_reaches_dmx_in_fixture_order()
{
    Rig rig;
    TEST_ASSERT_EQUAL(200, rig.call("POST", "/api/color",
        R"({"r":10,"g":20,"b":30,"a":40,"w":50,"uv":60})").status);
    rig.app.loop();
    TEST_ASSERT_EQUAL(10, rig.sentSlot(1));
    TEST_ASSERT_EQUAL(50, rig.sentSlot(4));  // SePar ch4 = white
    TEST_ASSERT_EQUAL(40, rig.sentSlot(5));  // SePar ch5 = amber
    TEST_ASSERT_EQUAL(60, rig.sentSlot(6));
    TEST_ASSERT_EQUAL(400, rig.call("POST", "/api/color", "[]").status);
}

void test_inline_fade_runs_and_reports_progress()
{
    Rig rig;
    TEST_ASSERT_EQUAL(200, rig.call("POST", "/api/fade",
        R"({"name":"t","from":{"r":0},"to":{"r":200},"seconds":10})")
        .status);
    rig.clock.advance(5000);
    rig.app.loop();
    auto s = rig.state();
    TEST_ASSERT_EQUAL_STRING("fade", s["output"]["mode"]);
    TEST_ASSERT_EQUAL(50, s["output"]["fade"]["progress"].as<int>());
    TEST_ASSERT_EQUAL(100, rig.sentSlot(1));
    rig.clock.advance(6000);
    rig.app.loop();
    TEST_ASSERT_EQUAL(200, rig.sentSlot(1));
    TEST_ASSERT_EQUAL_STRING("static", rig.state()["output"]["mode"]);
}

void test_saved_fade_by_index()
{
    Rig rig;
    TEST_ASSERT_EQUAL(200,
        rig.call("POST", "/api/fade", R"({"index":1})").status);
    TEST_ASSERT_EQUAL_STRING("Good night",
        rig.app.engine().fade().name.c_str());
    TEST_ASSERT_EQUAL(404,
        rig.call("POST", "/api/fade", R"({"index":9})").status);
}

void test_config_put_validates_persists_and_applies()
{
    Rig rig;
    TEST_ASSERT_EQUAL(400, rig.call("PUT", "/api/config",
        R"({"node":{"ip":"nope"}})").status);
    TEST_ASSERT_EQUAL(0, rig.store.saves);

    TEST_ASSERT_EQUAL(200, rig.call("PUT", "/api/config",
        R"({"node":{"ip":"2.0.0.1","universe":2},
            "fixture":{"layout":"RGB","address":100,"count":1}})").status);
    TEST_ASSERT_EQUAL(1, rig.store.saves);
    rig.call("POST", "/api/color", R"({"r":77})");
    rig.clock.advance(30);
    rig.app.loop();
    const auto* dmx = rig.udp.last(kOpDmx);
    TEST_ASSERT_TRUE(dmx->address == Ipv4::of(2, 0, 0, 1));
    TEST_ASSERT_EQUAL(2, dmx->data[14]);
    TEST_ASSERT_EQUAL(77, rig.sentSlot(100));
    TEST_ASSERT_EQUAL(0, rig.sentSlot(1));  // old patch cleared

    JsonDocument config;
    deserializeJson(config, rig.call("GET", "/api/config").body);
    TEST_ASSERT_EQUAL_STRING("2.0.0.1", config["node"]["ip"]);
}

void test_settings_survive_restart()
{
    Rig first;
    first.call("PUT", "/api/config", R"({"node":{"ip":"192.168.0.255"}})");
    fakes::FakeUdp udp;
    fakes::FakeClock clock;
    fakes::FakeHost host;
    App second(udp, clock, first.store, host);
    second.begin();
    TEST_ASSERT_EQUAL_STRING("192.168.0.255",
                             second.settings().node.ip.toString().c_str());
}

void test_corrupt_store_falls_back_to_defaults()
{
    fakes::FakeUdp udp;
    fakes::FakeClock clock;
    fakes::FakeHost host;
    fakes::MemoryStore store;
    store.json = "{broken";
    store.has = true;
    App app(udp, clock, store, host);
    app.begin();
    TEST_ASSERT_EQUAL_STRING("2.255.255.255",
                             app.settings().node.ip.toString().c_str());
}

void test_schedule_starts_fade_and_waits_for_clock()
{
    Rig rig;
    rig.clock.synced = false;
    rig.clock.local = {1, 7 * 3600 - 2};  // Monday 06:59:58
    rig.call("PUT", "/api/config",
             R"({"schedule":[{"time":"07:00","days":["mon"],"fade":0}]})");
    rig.app.loop();
    TEST_ASSERT_FALSE(rig.state()["clock"]["synced"].as<bool>());

    rig.clock.synced = true;
    rig.app.loop();  // first synced time, nothing due yet
    TEST_ASSERT_TRUE(rig.app.engine().mode() == LightEngine::Mode::Static);
    TEST_ASSERT_EQUAL(2, rig.state()["nextRun"]["inSeconds"].as<int>());
    rig.clock.advance(2000);
    rig.app.loop();
    TEST_ASSERT_TRUE(rig.app.engine().mode() == LightEngine::Mode::Fading);
    TEST_ASSERT_EQUAL_STRING("Sunrise", rig.app.engine().fade().name.c_str());
    TEST_ASSERT_EQUAL(0, rig.state()["output"]["fade"]["entry"].as<int>());
}

int runTests()
{
    UNITY_BEGIN();
    RUN_TEST(test_serves_page_and_unknown_routes);
    RUN_TEST(test_state_reports_link_and_nodes);
    RUN_TEST(test_poll_goes_to_host_broadcast);
    RUN_TEST(test_post_color_reaches_dmx_in_fixture_order);
    RUN_TEST(test_inline_fade_runs_and_reports_progress);
    RUN_TEST(test_saved_fade_by_index);
    RUN_TEST(test_config_put_validates_persists_and_applies);
    RUN_TEST(test_settings_survive_restart);
    RUN_TEST(test_corrupt_store_falls_back_to_defaults);
    RUN_TEST(test_schedule_starts_fade_and_waits_for_clock);
    return UNITY_END();
}

int main() { return runTests(); }
