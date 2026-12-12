// Colors, fixture channel layouts and the fade engine.

#include <unity.h>

#include <auto_artnet/Fixture.h>
#include <auto_artnet/LightEngine.h>

using namespace auto_artnet;

void setUp() {}
void tearDown() {}

void test_lerp_endpoints_and_midpoint()
{
    const Color a = Color::rgbawu(0, 255, 100, 0, 0, 0);
    const Color b = Color::rgbawu(255, 0, 100, 10, 0, 0);
    TEST_ASSERT_TRUE(lerp(a, b, 0, 1000) == a);
    TEST_ASSERT_TRUE(lerp(a, b, 1000, 1000) == b);
    const Color mid = lerp(a, b, 500, 1000);
    TEST_ASSERT_EQUAL(128, mid[Emitter::Red]);
    // 127.5 either way: rounding is symmetric for rising and falling.
    TEST_ASSERT_EQUAL(127, mid[Emitter::Green]);
    TEST_ASSERT_EQUAL(100, mid[Emitter::Blue]);
    TEST_ASSERT_EQUAL(5, mid[Emitter::Amber]);
    TEST_ASSERT_TRUE(lerp(a, b, 5, 0) == b);  // zero duration
}

void test_separ_hex_6ch_order_is_rgbwau()
{
    DmxUniverse u;
    FixturePatch patch;  // default: SePar Hex 6ch at address 1
    const Color c = Color::rgbawu(1, 2, 3, 4, 5, 6);
    TEST_ASSERT_TRUE(renderColor(patch, c, u));
    const uint8_t expected[] = {1, 2, 3, 5, 4, 6};  // ch4 W, ch5 A
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, u.data(), 6);
    TEST_ASSERT_EQUAL(0, u.get(7));
}

void test_8ch_layout_dimmer_and_unused_and_multiple_fixtures()
{
    DmxUniverse u;
    FixturePatch patch{"DRGBWAU-", 10, 2};
    TEST_ASSERT_TRUE(renderColor(patch, Color::rgbawu(9, 8, 7, 6, 5, 4), u));
    const uint8_t one[] = {255, 9, 8, 7, 5, 6, 4, 0};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(one, u.data() + 9, 8);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(one, u.data() + 17, 8);
    TEST_ASSERT_EQUAL(0, u.get(9));
    TEST_ASSERT_EQUAL(0, u.get(26));
}

void test_patch_validation()
{
    TEST_ASSERT_NULL(validatePatch({"RGBWAU", 507, 1}));
    TEST_ASSERT_NOT_NULL(validatePatch({"RGBWAU", 508, 1}));
    TEST_ASSERT_NOT_NULL(validatePatch({"RGBX", 1, 1}));
    TEST_ASSERT_NOT_NULL(validatePatch({"", 1, 1}));
    TEST_ASSERT_NOT_NULL(validatePatch({"RGB", 0, 1}));
    TEST_ASSERT_NOT_NULL(validatePatch({"RGB", 1, 0}));
    DmxUniverse u;
    TEST_ASSERT_FALSE(renderColor({"RGB", 512, 1}, Color{}, u));
}

Fade makeFade(uint32_t seconds)
{
    Fade f;
    f.name = "test";
    f.from = Color::rgbawu(0, 0, 0, 0, 0, 0);
    f.to = Color::rgbawu(200, 0, 0, 100, 0, 0);
    f.seconds = seconds;
    return f;
}

void test_engine_static_color()
{
    LightEngine e;
    e.setStatic(Color::rgbawu(1, 2, 3, 4, 5, 6));
    TEST_ASSERT_TRUE(e.mode() == LightEngine::Mode::Static);
    TEST_ASSERT_EQUAL(3, e.update(12345)[Emitter::Blue]);
    TEST_ASSERT_EQUAL(1000, e.progress());
}

void test_engine_fade_progress_and_hold_end()
{
    LightEngine e;
    e.startFade(makeFade(10), 5000);
    TEST_ASSERT_EQUAL(0, e.color()[Emitter::Red]);
    TEST_ASSERT_EQUAL(100, e.update(10000)[Emitter::Red]);
    TEST_ASSERT_EQUAL(500, e.progress());
    TEST_ASSERT_EQUAL(5000, e.remainingMs());
    TEST_ASSERT_EQUAL(200, e.update(15000)[Emitter::Red]);
    TEST_ASSERT_TRUE(e.mode() == LightEngine::Mode::Static);
    TEST_ASSERT_EQUAL(100, e.update(99999)[Emitter::Amber]);
}

void test_engine_resume_with_elapsed_offset()
{
    LightEngine e;
    e.startFade(makeFade(100), 0, 75000);
    TEST_ASSERT_EQUAL(150, e.color()[Emitter::Red]);
    TEST_ASSERT_EQUAL(750, e.progress());
}

void test_engine_survives_millis_wrap()
{
    LightEngine e;
    e.startFade(makeFade(10), 0xFFFFF000u);  // ~4 s before the wrap
    TEST_ASSERT_EQUAL(100, e.update(0xFFFFF000u + 5000)[Emitter::Red]);
}

void test_zero_second_fade_jumps_to_target()
{
    LightEngine e;
    e.startFade(makeFade(0), 100);
    TEST_ASSERT_TRUE(e.mode() == LightEngine::Mode::Static);
    TEST_ASSERT_EQUAL(200, e.color()[Emitter::Red]);
}

int runTests()
{
    UNITY_BEGIN();
    RUN_TEST(test_lerp_endpoints_and_midpoint);
    RUN_TEST(test_separ_hex_6ch_order_is_rgbwau);
    RUN_TEST(test_8ch_layout_dimmer_and_unused_and_multiple_fixtures);
    RUN_TEST(test_patch_validation);
    RUN_TEST(test_engine_static_color);
    RUN_TEST(test_engine_fade_progress_and_hold_end);
    RUN_TEST(test_engine_resume_with_elapsed_offset);
    RUN_TEST(test_engine_survives_millis_wrap);
    RUN_TEST(test_zero_second_fade_jumps_to_target);
    return UNITY_END();
}

int main() { return runTests(); }
