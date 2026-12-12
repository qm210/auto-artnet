#include "Scheduler.h"

namespace auto_artnet {

namespace {

uint32_t weekSeconds(const LocalTime& t)
{
    return (t.weekday % 7) * kSecondsPerDay + t.secondsOfDay % kSecondsPerDay;
}

// Seconds since the most recent start of `entry` at or before `now`.
// Returns kSecondsPerWeek if the entry never runs.
uint32_t ageOfLastStart(const ScheduleEntry& entry, uint32_t now)
{
    uint32_t best = kSecondsPerWeek;
    for (uint32_t day = 0; day < 7; ++day) {
        if (!(entry.weekdays & (1u << day))) continue;
        const uint32_t start = day * kSecondsPerDay + entry.secondsOfDay;
        const uint32_t age = (now + kSecondsPerWeek - start) % kSecondsPerWeek;
        if (age < best) best = age;
    }
    return best;
}

bool usable(const ScheduleEntry& entry, const std::vector<Fade>& fades)
{
    return entry.enabled && entry.weekdays & kEveryDay &&
           entry.secondsOfDay < kSecondsPerDay &&
           entry.fadeIndex < fades.size();
}

} // namespace

bool Scheduler::poll(const std::vector<ScheduleEntry>& entries,
                     const std::vector<Fade>& fades, const LocalTime& now,
                     ScheduleHit& hit)
{
    const uint32_t current = weekSeconds(now);
    const uint32_t step =
        (current + kSecondsPerWeek - last_) % kSecondsPerWeek;
    const bool jumped = !hasLast_ || step > kMaxStepSeconds;
    if (hasLast_ && step == 0) return false;
    last_ = current;
    hasLast_ = true;

    // Normal progress: starts in (last, now] fire, i.e. age < step.
    // After a jump: resume a fade whose time window covers now.
    bool found = false;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        if (!usable(entries[i], fades)) continue;
        const uint32_t age = ageOfLastStart(entries[i], current);
        const bool due = jumped ? age < fades[entries[i].fadeIndex].seconds
                                : age < step;
        // Several due entries: the one that started last wins.
        if (due && (!found || age < hit.lateSeconds)) {
            hit = {i, age};
            found = true;
        }
    }
    return found;
}

bool nextStart(const std::vector<ScheduleEntry>& entries,
               const LocalTime& now, std::size_t& entry,
               uint32_t& inSeconds)
{
    const uint32_t current = weekSeconds(now);
    bool found = false;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& e = entries[i];
        if (!e.enabled || !(e.weekdays & kEveryDay)) continue;
        uint32_t until = kSecondsPerWeek + 1;
        for (uint32_t day = 0; day < 7; ++day) {
            if (!(e.weekdays & (1u << day))) continue;
            const uint32_t start = day * kSecondsPerDay + e.secondsOfDay;
            const uint32_t delta =
                (start + kSecondsPerWeek - current) % kSecondsPerWeek;
            // A start right now is already running; next is in a week.
            const uint32_t next = delta ? delta : kSecondsPerWeek;
            if (next < until) until = next;
        }
        if (until <= kSecondsPerWeek && (!found || until < inSeconds)) {
            entry = i;
            inSeconds = until;
            found = true;
        }
    }
    return found;
}

} // namespace auto_artnet
