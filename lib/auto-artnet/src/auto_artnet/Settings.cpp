#include "Settings.h"

#include <cstdio>

#include <ArduinoJson.h>

#include "JsonCodec.h"
#include "Keyframe.h"

namespace auto_artnet {

// Helper: build KeyframeAnimation from raw frame data
// Format: {elapsedSec, R, G, B, A(amber), W(white), UV}
static KeyframeAnimation makePreset(const char* name,
    std::size_t frameCount,
    const uint8_t frames[][7],
    uint16_t totalDuration,
    LoopMode loopMode = LoopMode::Loop,
    float speed = 1.0f)
{
    KeyframeAnimation anim;
    anim.name = name;
    anim.loopMode = loopMode;
    anim.speedMultiplier = speed;
    for (std::size_t i = 0; i < frameCount; i++) {
        Keyframe kf;
        kf.time = frames[i][0];
        kf.color = Color::rgbawu(frames[i][1], frames[i][2], frames[i][3],
                                 frames[i][4], frames[i][5], frames[i][6]);
        anim.frames.push_back(kf);
    }
    return anim;
}

// ── 15 preset looping animations ──────────────────────────────
// All presets loop seamlessly (final color == first color).

// 1. Synth Wave / Tokyo — magenta-cyan pulse with UV shimmer
static KeyframeAnimation presetSynthWave()
{
    static const uint8_t frames[][7] = {
        {   0, 180,  20, 200,  80,  40, 120},  // magenta-pink
        {   3,  20, 100, 240,  60,  20, 200},  // cyan-blue
        {   6, 220,  60, 180, 100,  80,  80},  // deep magenta
        {   9,  40, 140, 255,  40,  40, 240},  // bright cyan
    };
    return makePreset("Synth Wave / Tokyo", 4, frames, 9, LoopMode::Loop, 1.0f);
}

// 2. Meadow at Dawn — greens and amber warming to white
static KeyframeAnimation presetMeadowDawn()
{
    static const uint8_t frames[][7] = {
        {   0,  20, 120,  40, 100,  20,  20},  // dark green-amber
        {   5,  40, 180,  60, 180,  80,  40},  // fresh green
        {  10, 180, 220,  60, 200, 180,  60},  // dawn gold
        {  15,  20, 120,  40, 100,  20,  20},  // loop back
    };
    return makePreset("Meadow at Dawn", 3, frames, 15, LoopMode::Loop, 0.8f);
}

// 3. Red Light District — deep reds, purples, UV glow
static KeyframeAnimation presetRedLightDistrict()
{
    static const uint8_t frames[][7] = {
        {   0, 220,  20,  20, 120,  40, 160},  // deep red-UV
        {   4, 100,   0,  80,  80,  20, 240},  // purple glow
        {   8, 180,  40,  40, 160,  60, 100},  // warm red
        {  12, 220,  20,  20, 120,  40, 160},  // loop
    };
    return makePreset("Red Light District", 3, frames, 12, LoopMode::Loop, 0.7f);
}

// 4. Inferno / Gothic — oranges, reds, blacks, amber fire
static KeyframeAnimation presetInferno()
{
    static const uint8_t frames[][7] = {
        {   0, 240,  60,   0, 180,  40,  20},  // flame orange
        {   3, 200,  20,   0, 100,  20,  20},  // deep red fire
        {   6, 255, 120,  20, 200,  80,  40},  // bright amber-red
        {   9, 160,   0,   0,  60,  20,  20},  // dark embers
        {  12, 240,  60,   0, 180,  40,  20},  // loop
    };
    return makePreset("Inferno / Gothic", 4, frames, 12, LoopMode::Loop, 1.2f);
}

// 5. Ocean Fresh — teals, cyans, whites, UV depth
static KeyframeAnimation presetOceanFresh()
{
    static const uint8_t frames[][7] = {
        {   0,  20, 160, 200,  40, 100, 160},  // teal-cyan
        {   5,  40, 100, 220,  60, 160, 200},  // bright cyan-white
        {  10,  10, 120, 180,  30,  80, 140},  // deep teal
        {  15,  20, 160, 200,  40, 100, 160},  // loop
    };
    return makePreset("Ocean Fresh", 3, frames, 15, LoopMode::Loop, 0.6f);
}

// 6. Cosmic Drift — purples, blues, twinkling white/UV
static KeyframeAnimation presetCosmicDrift()
{
    static const uint8_t frames[][7] = {
        {   0,  40,  20, 160,  80,  40, 200},  // deep purple
        {   6,  80,  40, 200, 120,  80, 240},  // bright indigo
        {  12,  20,  10, 100,  60,  20, 160},  // space dark
        {  18,  40,  20, 160,  80,  40, 200},  // loop
    };
    return makePreset("Cosmic Drift", 3, frames, 18, LoopMode::Loop, 0.5f);
}

// 7. Bioluminescent Forest — neon greens, cyans, deep darks
static KeyframeAnimation presetBioluminescentForest()
{
    static const uint8_t frames[][7] = {
        {   0,  20, 220,  60, 140,  20, 120},  // neon green-cyan
        {   4,  60, 255, 100, 180,  60, 180},  // bright biolum
        {   8,  10, 180,  40,  80,  20,  80},  // dark glow
        {  12,  20, 220,  60, 140,  20, 120},  // loop
    };
    return makePreset("Bioluminescent Forest", 3, frames, 12, LoopMode::Loop, 0.7f);
}

// 8. Warm Candlelight — ambers, warm whites, gentle flicker
static KeyframeAnimation presetWarmCandlelight()
{
    static const uint8_t frames[][7] = {
        {   0, 200, 100,  20, 200, 140,  20},  // warm amber-white
        {   2, 180,  80,  10, 160, 100,  20},  // dimmer amber
        {   4, 220, 120,  30, 220, 160,  40},  // bright candle
        {   6, 160,  70,   5, 140,  80,  20},  // fading ember
        {   8, 200, 100,  20, 200, 140,  20},  // loop
    };
    return makePreset("Warm Candlelight", 4, frames, 8, LoopMode::Loop, 0.4f);
}

// 9. Monochrome Noir — whites, grays, blacks, UV accents
static KeyframeAnimation presetMonochromeNoir()
{
    static const uint8_t frames[][7] = {
        {   0, 200, 200, 200,  20, 200, 160},  // white-UV
        {   5,  60,  60,  60,  20,  60,  80},  // dark gray
        {  10, 160, 160, 160,  20, 160, 120},  // medium gray-UV
        {  15, 20,  20,  20,  20,  20,  40},  // near black
        {  20, 200, 200, 200,  20, 200, 160},  // loop
    };
    return makePreset("Monochrome Noir", 4, frames, 20, LoopMode::Loop, 0.5f);
}

// 10. Electric Sunset — oranges, purples, pinks, deep blues
static KeyframeAnimation presetElectricSunset()
{
    static const uint8_t frames[][7] = {
        {   0, 240, 100,  20, 180, 120,  40},  // orange-pink
        {   5, 180,  40, 160, 120,  80, 120},  // purple dusk
        {  10,  40,  20, 120,  60,  40, 200},  // twilight blue
        {  15, 240, 100,  20, 180, 120,  40},  // loop
    };
    return makePreset("Electric Sunset", 3, frames, 15, LoopMode::Loop, 0.7f);
}

// 11. Aurora Borealis — greens, teals, purples, whites
static KeyframeAnimation presetAuroraBorealis()
{
    static const uint8_t frames[][7] = {
        {   0,  40, 200,  80, 100,  40, 100},  // green aurora
        {   6,  20, 160, 160,  80,  60, 160},  // teal wave
        {  12,  80,  40, 180,  60,  40, 200},  // purple flash
        {  18,  40, 200,  80, 100,  40, 100},  // loop
    };
    return makePreset("Aurora Borealis", 3, frames, 18, LoopMode::Loop, 0.6f);
}

// 12. Neon Circus — rapid RGBAW cycling with UV spikes
static KeyframeAnimation presetNeonCircus()
{
    static const uint8_t frames[][7] = {
        {   0, 240,  40,  40, 120,  20, 100},  // red
        {   2,  40, 240,  40, 100,  20,  80},  // green
        {   4,  40,  40, 240,  80,  20, 120},  // blue
        {   6, 200,  80, 200, 140,  40, 160},  // magenta
        {   8, 240, 200,  40, 160, 100,  40},  // yellow
        {  10,  40, 240, 240, 100,  80, 180},  // cyan
        {  12, 240,  40,  40, 120,  20, 100},  // loop
    };
    return makePreset("Neon Circus", 6, frames, 12, LoopMode::Loop, 1.5f);
}

// 13. Blacklight Party — UV heavy with purple/pink/green hits
static KeyframeAnimation presetBlacklightParty()
{
    static const uint8_t frames[][7] = {
        {   0,  60,  20, 120,  40,  20, 240},  // UV-dominant
        {   3, 120,  20,  40,  80,  20, 200},  // red-UV
        {   6,  20, 160,  40,  60,  20, 180},  // green-UV
        {   9, 100,  40, 100, 100,  40, 220},  // purple-UV
        {  12,  60,  20, 120,  40,  20, 240},  // loop
    };
    return makePreset("Blacklight Party", 4, frames, 12, LoopMode::Loop, 1.2f);
}

// 14. Midnight Jazz — deep purples, moody reds, soft whites
static KeyframeAnimation presetMidnightJazz()
{
    static const uint8_t frames[][7] = {
        {   0,  80,  20, 120,  60,  40, 140},  // deep purple
        {   6, 140,  40,  60, 100,  60,  80},  // warm red-purple
        {  12,  40,  10,  80,  40,  20, 100},  // dark moody
        {  18,  80,  20, 120,  60,  40, 140},  // loop
    };
    return makePreset("Midnight Jazz", 3, frames, 18, LoopMode::Loop, 0.5f);
}

// 15. Violet Hour — lavenders, pinks, soft UV, dreamy whites
static KeyframeAnimation presetVioletHour()
{
    static const uint8_t frames[][7] = {
        {   0, 140,  80, 180, 120,  80, 160},  // lavender
        {   5, 180,  60, 140, 100, 100, 200},  // pink-purple
        {  10, 100,  40, 160,  80,  60, 140},  // deep violet
        {  15, 140,  80, 180, 120,  80, 160},  // loop
    };
    return makePreset("Violet Hour", 3, frames, 15, LoopMode::Loop, 0.6f);
}

// 16. Radioactive — neon green, amber, UV glow, pulsing radiation
static KeyframeAnimation presetRadioactive()
{
    static const uint8_t frames[][7] = {
        {   0,  40, 255,  20, 160,  80, 180},  // bright neon green
        {   3,  80, 240,  40, 200, 120, 220},  // green-white pulse
        {   6, 200, 180,  40, 220, 200, 140},  // amber-green flash
        {   9,  20, 200,  10, 100,  40, 200},  // deep green-UV
        {  12,  40, 255,  20, 160,  80, 180},  // loop back
    };
    return makePreset("Radioactive", 4, frames, 12, LoopMode::Loop, 0.9f);
}

Settings defaultSettings()
{
    Settings s;
    s.startupColor = Color::rgbawu(0, 0, 0, 80, 40, 0);
    Fade sunrise;
    sunrise.name = "Sunrise";
    sunrise.from = Color{};
    sunrise.to = Color::rgbawu(0, 0, 0, 255, 180, 0);
    sunrise.seconds = 900;
    Fade night;
    night.name = "Good night";
    night.from = Color::rgbawu(0, 0, 0, 200, 60, 0);
    night.to = Color{};
    night.seconds = 600;
    s.fades = {sunrise, night};

    // 15 preset looping animations — loaded on first boot
    s.keyframeAnimations.push_back(presetSynthWave());
    s.keyframeAnimations.push_back(presetMeadowDawn());
    s.keyframeAnimations.push_back(presetRedLightDistrict());
    s.keyframeAnimations.push_back(presetInferno());
    s.keyframeAnimations.push_back(presetOceanFresh());
    s.keyframeAnimations.push_back(presetCosmicDrift());
    s.keyframeAnimations.push_back(presetBioluminescentForest());
    s.keyframeAnimations.push_back(presetWarmCandlelight());
    s.keyframeAnimations.push_back(presetMonochromeNoir());
    s.keyframeAnimations.push_back(presetElectricSunset());
    s.keyframeAnimations.push_back(presetAuroraBorealis());
    s.keyframeAnimations.push_back(presetNeonCircus());
    s.keyframeAnimations.push_back(presetBlacklightParty());
    s.keyframeAnimations.push_back(presetMidnightJazz());
    s.keyframeAnimations.push_back(presetVioletHour());
    s.keyframeAnimations.push_back(presetRadioactive());  // 16th preset

    ScheduleEntry morning;
    morning.secondsOfDay = 7 * 3600;
    morning.weekdays = 0x3E;  // Monday ... Friday
    morning.fadeIndex = 0;
    morning.enabled = false;  // opt-in, avoid surprises on first boot
    s.schedule = {morning};
    return s;
}

const char* validateSettings(const Settings& s)
{
    if (s.node.ip.isZero()) return "node IP must not be 0.0.0.0";
    if (s.node.universe > kMaxPortAddress)
        return "universe must be 0-32767";
    if (const char* error = validatePatch(s.fixture)) return error;
    if (s.fades.size() > kMaxFades) return "too many fades (max 16)";
    for (const auto& fade : s.fades) {
        if (fade.name.empty() || fade.name.size() > kMaxNameLength)
            return "fade names need 1-32 characters";
        if (fade.seconds > kMaxFadeSeconds)
            return "fade duration must be 0-86400 s";
    }
    if (s.keyframeAnimations.size() > kMaxKeyframeAnimations)
        return "too many keyframe animations (max 16)";
    for (const auto& anim : s.keyframeAnimations) {
        if (anim.name.empty() || anim.name.size() > kMaxNameLength)
            return "keyframe animation names need 1-32 characters";
        if (anim.frames.size() < 2)
            return "each animation needs at least 2 keyframes";
        if (anim.frames.size() > kMaxKeyframesPerAnimation)
            return "too many keyframes per animation (max 32)";
        for (const auto& kf : anim.frames) {
            if (kf.time > kMaxFadeSeconds)
                return "keyframe time out of range";
        }
    }
    if (s.schedule.size() > kMaxScheduleEntries)
        return "too many schedule entries (max 16)";
    for (const auto& entry : s.schedule) {
        if (entry.secondsOfDay >= kSecondsPerDay)
            return "schedule time must be 00:00-23:59";
        if (entry.fadeIndex >= s.fades.size())
            return "schedule entry refers to a missing fade";
    }
    return nullptr;
}

bool parseTimeOfDay(const char* text, uint32_t& seconds)
{
    if (!text) return false;
    unsigned h = 0, m = 0, sec = 0;
    char tail = 0;
    const int n = std::sscanf(text, "%2u:%2u:%2u%c", &h, &m, &sec, &tail);
    if (n < 2 || n > 3 || h > 23 || m > 59 || sec > 59) return false;
    seconds = h * 3600 + m * 60 + (n == 3 ? sec : 0);
    return true;
}

std::string formatTimeOfDay(uint32_t seconds)
{
    char text[12];
    seconds %= kSecondsPerDay;
    std::snprintf(text, sizeof text, "%02u:%02u:%02u",
                  unsigned(seconds / 3600 % 24), unsigned(seconds / 60 % 60),
                  unsigned(seconds % 60));
    return text;
}

std::string settingsToJson(const Settings& s)
{
    JsonDocument doc;
    writeSettings(doc.to<JsonObject>(), s);
    std::string out;
    serializeJson(doc, out);
    return out;
}

bool settingsFromJson(const std::string& json, Settings& out,
                      std::string& error)
{
    JsonDocument doc;
    const auto status = deserializeJson(doc, json);
    if (status) {
        error = std::string("invalid JSON: ") + status.c_str();
        return false;
    }
    if (!doc.is<JsonObjectConst>()) {
        error = "expected a JSON object";
        return false;
    }
    Settings parsed = out;
    if (!readSettings(doc.as<JsonObjectConst>(), parsed, error))
        return false;
    if (const char* invalid = validateSettings(parsed)) {
        error = invalid;
        return false;
    }
    out = std::move(parsed);
    return true;
}

} // namespace auto_artnet
