#pragma once

#include <string>
#include <vector>

#include "ArtNetLink.h"
#include "Color.h"
#include "Fixture.h"
#include "Keyframe.h"
#include "LightEngine.h"
#include "Scheduler.h"

namespace auto_artnet {

constexpr std::size_t kMaxFades = 16;
constexpr std::size_t kMaxKeyframeAnimations = 16;
constexpr std::size_t kMaxScheduleEntries = 16;
constexpr std::size_t kMaxNameLength = 32;
constexpr std::size_t kMaxKeyframesPerAnimation = 32;

// Everything the user can configure; persisted as one JSON document.
struct Settings {
    NodeTarget node;
    FixturePatch fixture;
    Color startupColor;  // shown after boot until a fade runs
    std::vector<Fade> fades;
    std::vector<KeyframeAnimation> keyframeAnimations;
    std::vector<ScheduleEntry> schedule;
};

// Factory defaults: AIR2DMX hotspot broadcast, one SePar Hex at
// address 1 in 6-channel mode, a sunrise fade at 07:00 on weekdays.
Settings defaultSettings();

// Returns an error message, or nullptr if valid.
const char* validateSettings(const Settings& settings);

std::string settingsToJson(const Settings& settings);
// Missing keys keep the values from `out`; returns false (and leaves
// `out` untouched) on syntax or validation errors.
bool settingsFromJson(const std::string& json, Settings& out,
                      std::string& error);

// "07:30" or "07:30:15" <-> seconds of day.
bool parseTimeOfDay(const char* text, uint32_t& seconds);
std::string formatTimeOfDay(uint32_t seconds);

} // namespace auto_artnet
