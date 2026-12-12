#pragma once

#include <cstdint>
#include <vector>

#include "LightEngine.h"
#include "Platform.h"

namespace auto_artnet {

constexpr uint32_t kSecondsPerDay = 86400;
constexpr uint32_t kSecondsPerWeek = 7 * kSecondsPerDay;
constexpr uint8_t kEveryDay = 0x7F;

// "Run fade `fadeIndex` at `secondsOfDay` on the days in `weekdays`".
// weekdays: bit 0 = Sunday ... bit 6 = Saturday.
struct ScheduleEntry {
    bool enabled = true;
    uint32_t secondsOfDay = 0;
    uint8_t weekdays = kEveryDay;
    uint16_t fadeIndex = 0;
};

struct ScheduleHit {
    std::size_t entry = 0;
    uint32_t lateSeconds = 0;  // time since the scheduled start
};

// Watches local time and reports when an entry starts. Feed it the
// current time every loop; it only remembers the last time it saw.
class Scheduler {
public:
    // Steps up to this size count as normal clock progress. Bigger
    // jumps (first SNTP sync, PC resumed from sleep, DST change) do not
    // fire everything in between; instead a fade that would still be
    // running is resumed in the middle.
    static constexpr uint32_t kMaxStepSeconds = 120;

    bool poll(const std::vector<ScheduleEntry>& entries,
              const std::vector<Fade>& fades, const LocalTime& now,
              ScheduleHit& hit);
    void reset() { hasLast_ = false; }

private:
    uint32_t last_ = 0;  // seconds since Sunday 00:00
    bool hasLast_ = false;
};

// Seconds until the next start of any enabled entry; false if none.
bool nextStart(const std::vector<ScheduleEntry>& entries,
               const LocalTime& now, std::size_t& entry,
               uint32_t& inSeconds);

} // namespace auto_artnet
