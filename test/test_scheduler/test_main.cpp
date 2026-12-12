#include <unity.h>

#include <auto_artnet/Scheduler.h>

using namespace auto_artnet;

namespace {

std::vector<Fade> fades;
std::vector<ScheduleEntry> entries;

LocalTime at(uint8_t weekday, unsigned h, unsigned m, unsigned s = 0)
{
    return {weekday, h * 3600 + m * 60 + s};
}

ScheduleEntry entry(unsigned h, unsigned m, uint8_t days = kEveryDay,
                    uint16_t fade = 0)
{
    ScheduleEntry e;
    e.secondsOfDay = h * 3600 + m * 60;
    e.weekdays = days;
    e.fadeIndex = fade;
    return e;
}

} // namespace

void setUp()
{
    Fade f;
    f.name = "ten minutes";
    f.seconds = 600;
    fades = {f};
    entries = {entry(7, 0)};
}
void tearDown() {}

void test_fires_once_when_time_passes()
{
    Scheduler s;
    ScheduleHit hit;
    TEST_ASSERT_FALSE(s.poll(entries, fades, at(1, 6, 59, 58), hit));
    TEST_ASSERT_FALSE(s.poll(entries, fades, at(1, 6, 59, 59), hit));
    TEST_ASSERT_TRUE(s.poll(entries, fades, at(1, 7, 0, 0), hit));
    TEST_ASSERT_EQUAL(0, hit.entry);
    TEST_ASSERT_EQUAL(0, hit.lateSeconds);
    TEST_ASSERT_FALSE(s.poll(entries, fades, at(1, 7, 0, 0), hit));
    TEST_ASSERT_FALSE(s.poll(entries, fades, at(1, 7, 0, 1), hit));
}

void test_small_gap_fires_late()
{
    Scheduler s;
    ScheduleHit hit;
    s.poll(entries, fades, at(1, 6, 59, 30), hit);
    TEST_ASSERT_TRUE(s.poll(entries, fades, at(1, 7, 0, 20), hit));
    TEST_ASSERT_EQUAL(20, hit.lateSeconds);
}

void test_weekday_mask()
{
    entries = {entry(7, 0, 1u << 6)};  // Saturday only
    Scheduler s;
    ScheduleHit hit;
    s.poll(entries, fades, at(5, 6, 59, 59), hit);
    TEST_ASSERT_FALSE(s.poll(entries, fades, at(5, 7, 0, 0), hit));
    s.reset();
    s.poll(entries, fades, at(6, 6, 59, 59), hit);
    TEST_ASSERT_TRUE(s.poll(entries, fades, at(6, 7, 0, 0), hit));
}

void test_midnight_and_week_wrap()
{
    entries = {entry(0, 0, 1u << 0)};  // Sunday 00:00
    Scheduler s;
    ScheduleHit hit;
    s.poll(entries, fades, at(6, 23, 59, 59), hit);
    TEST_ASSERT_TRUE(s.poll(entries, fades, at(0, 0, 0, 1), hit));
    TEST_ASSERT_EQUAL(1, hit.lateSeconds);
}

void test_first_sync_resumes_running_fade()
{
    Scheduler s;
    ScheduleHit hit;
    TEST_ASSERT_TRUE(s.poll(entries, fades, at(1, 7, 4, 0), hit));
    TEST_ASSERT_EQUAL(240, hit.lateSeconds);
    s.reset();
    // 7:10 is exactly the end of the 600 s fade: nothing left to run.
    TEST_ASSERT_FALSE(s.poll(entries, fades, at(1, 7, 10, 0), hit));
}

void test_clock_jump_does_not_fire_finished_entries()
{
    Scheduler s;
    ScheduleHit hit;
    s.poll(entries, fades, at(1, 6, 0, 0), hit);
    // PC wakes up at 9:00: the 7:00 fade is long over.
    TEST_ASSERT_FALSE(s.poll(entries, fades, at(1, 9, 0, 0), hit));
}

void test_disabled_and_dangling_entries_are_ignored()
{
    entries = {entry(7, 0), entry(7, 0, kEveryDay, 5)};
    entries[0].enabled = false;
    Scheduler s;
    ScheduleHit hit;
    s.poll(entries, fades, at(1, 6, 59, 59), hit);
    TEST_ASSERT_FALSE(s.poll(entries, fades, at(1, 7, 0, 0), hit));
}

void test_latest_of_several_due_entries_wins()
{
    entries = {entry(7, 0), entry(7, 1)};
    Scheduler s;
    ScheduleHit hit;
    s.poll(entries, fades, at(1, 6, 59, 30), hit);
    TEST_ASSERT_TRUE(s.poll(entries, fades, at(1, 7, 1, 10), hit));
    TEST_ASSERT_EQUAL(1, hit.entry);
}

void test_next_start()
{
    entries = {entry(7, 0, 1u << 1), entry(22, 0)};
    std::size_t index = 99;
    uint32_t in = 0;
    TEST_ASSERT_TRUE(nextStart(entries, at(1, 6, 0, 0), index, in));
    TEST_ASSERT_EQUAL(0, index);
    TEST_ASSERT_EQUAL(3600, in);
    TEST_ASSERT_TRUE(nextStart(entries, at(1, 8, 0, 0), index, in));
    TEST_ASSERT_EQUAL(1, index);
    TEST_ASSERT_EQUAL(14 * 3600, in);
    entries = {entry(7, 0, 1u << 1)};
    TEST_ASSERT_TRUE(nextStart(entries, at(1, 7, 0, 0), index, in));
    TEST_ASSERT_EQUAL(kSecondsPerWeek, in);
}

int runTests()
{
    UNITY_BEGIN();
    RUN_TEST(test_fires_once_when_time_passes);
    RUN_TEST(test_small_gap_fires_late);
    RUN_TEST(test_weekday_mask);
    RUN_TEST(test_midnight_and_week_wrap);
    RUN_TEST(test_first_sync_resumes_running_fade);
    RUN_TEST(test_clock_jump_does_not_fire_finished_entries);
    RUN_TEST(test_disabled_and_dangling_entries_are_ignored);
    RUN_TEST(test_latest_of_several_due_entries_wins);
    RUN_TEST(test_next_start);
    return UNITY_END();
}

int main() { return runTests(); }
