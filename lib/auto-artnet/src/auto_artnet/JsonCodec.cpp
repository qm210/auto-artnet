#include "JsonCodec.h"

#include <cstdio>

#include "Keyframe.h"

namespace auto_artnet {

namespace {

const char* const kDayKeys[7] = {"sun", "mon", "tue", "wed",
                                 "thu", "fri", "sat"};

const char* kInterpStr(Interpolation i) {
    switch (i) {
    case Interpolation::Linear: return "linear";
    case Interpolation::Hold:   return "hold";
    }
    return "linear";
}

bool readInterp(JsonVariantConst in, Interpolation& out) {
    if (in.is<JsonVariantConst>()) {
        std::string s = in.as<std::string>();
        if (s == "hold") { out = Interpolation::Hold; return true; }
    }
    out = Interpolation::Linear;
    return true;
}

const char* kLoopStr(LoopMode m) {
    switch (m) {
    case LoopMode::Once:   return "once";
    case LoopMode::Loop:   return "loop";
    case LoopMode::Reverse: return "reverse";
    }
    return "once";
}

bool readLoop(JsonVariantConst in, LoopMode& out) {
    if (in.is<JsonVariantConst>()) {
        std::string s = in.as<std::string>();
        if (s == "loop") { out = LoopMode::Loop; return true; }
        if (s == "reverse") { out = LoopMode::Reverse; return true; }
    }
    out = LoopMode::Once;
    return true;
}

template <typename T>
bool readInt(JsonVariantConst value, long low, long high, T& out)
{
    if (value.isNull()) return true;  // optional: keep current value
    if (!value.is<long>()) return false;
    const long v = value.as<long>();
    if (v < low || v > high) return false;
    out = T(v);
    return true;
}

bool fail(std::string& error, const char* message)
{
    error = message;
    return false;
}

} // namespace

void writeColor(JsonObject out, const Color& color)
{
    for (std::size_t i = 0; i < kEmitterCount; ++i)
        out[kEmitterKeys[i]] = color.levels[i];
}

bool readColor(JsonVariantConst in, Color& color)
{
    if (!in.is<JsonObjectConst>()) return false;
    Color parsed = color;
    for (std::size_t i = 0; i < kEmitterCount; ++i) {
        JsonVariantConst value = in[kEmitterKeys[i]];
        if (value.isNull()) continue;
        if (!value.is<long>()) return false;
        const long v = value.as<long>();
        parsed.levels[i] = uint8_t(v < 0 ? 0 : v > 255 ? 255 : v);
    }
    color = parsed;
    return true;
}

void writeFade(JsonObject out, const Fade& fade)
{
    out["name"] = fade.name;
    writeColor(out["from"].to<JsonObject>(), fade.from);
    writeColor(out["to"].to<JsonObject>(), fade.to);
    out["seconds"] = fade.seconds;
}

void writeKeyframe(JsonObject out, const Keyframe& kf)
{
    writeColor(out, kf.color);
    out["time"] = kf.time;
    out["nextMode"] = kInterpStr(kf.nextMode);
}

void writeKeyframeAnimation(JsonObject out, const KeyframeAnimation& anim)
{
    out["name"] = anim.name;
    out["loopMode"] = kLoopStr(anim.loopMode);
    out["speed"] = anim.speedMultiplier;
    out["defaultInterpolation"] = kInterpStr(anim.defaultInterpolation);
    JsonArray frames = out["frames"].to<JsonArray>();
    for (const auto& kf : anim.frames)
        writeKeyframe(frames.add<JsonObject>(), kf);
}

bool readKeyframe(JsonVariantConst in, Keyframe& kf, std::string& error)
{
    if (!in.is<JsonObjectConst>())
        return fail(error, "keyframe: object expected");
    Keyframe parsed;
    if (!readColor(in, parsed.color))
        return fail(error, "keyframe color expected");
    if (in["time"].is<long>()) parsed.time = (uint32_t)in["time"].as<long>();
    if (in["nextMode"].is<const char*>()) {
        std::string s = in["nextMode"].as<std::string>();
        parsed.nextMode = (s == "hold") ? Interpolation::Hold
                                        : Interpolation::Linear;
    }
    kf = parsed;
    return true;
}

bool readKeyframeAnimation(JsonVariantConst in, KeyframeAnimation& anim,
                           std::string& error)
{
    if (!in.is<JsonObjectConst>())
        return fail(error, "keyframe animation: object expected");
    KeyframeAnimation parsed;
    if (in["name"].is<const char*>())
        parsed.name = in["name"].as<std::string>();
    readLoop(in["loopMode"], parsed.loopMode);
    if (in["speed"].is<long>())
        parsed.speedMultiplier = (float)in["speed"].as<long>() / 10;
    if (in["defaultInterpolation"].is<const char*>()) {
        std::string s = in["defaultInterpolation"].as<std::string>();
        parsed.defaultInterpolation = (s == "hold") ? Interpolation::Hold
                                                    : Interpolation::Linear;
    }
    if (in["frames"].is<JsonArrayConst>()) {
        JsonArrayConst frames = in["frames"].as<JsonArrayConst>();
        for (JsonVariantConst kf : frames) {
            Keyframe frame;
            if (!readKeyframe(kf, frame, error)) return false;
            parsed.frames.push_back(frame);
        }
    }
    anim = parsed;
    return true;
}

bool readFade(JsonVariantConst in, Fade& fade, std::string& error)
{
    if (!in.is<JsonObjectConst>()) return fail(error, "fade: object expected");
    Fade parsed = fade;
    if (in["name"].is<const char*>()) parsed.name = in["name"].as<const char*>();
    if (!in["from"].isNull() && !readColor(in["from"], parsed.from))
        return fail(error, "fade.from: color object expected");
    if (!in["to"].isNull() && !readColor(in["to"], parsed.to))
        return fail(error, "fade.to: color object expected");
    if (!readInt(in["seconds"], 0, long(kMaxFadeSeconds), parsed.seconds))
        return fail(error, "fade.seconds must be 0-86400");
    fade = std::move(parsed);
    return true;
}

void writeSettings(JsonObject out, const Settings& s)
{
    JsonObject node = out["node"].to<JsonObject>();
    node["ip"] = s.node.ip.toString();
    node["universe"] = s.node.universe;

    JsonObject fixture = out["fixture"].to<JsonObject>();
    fixture["layout"] = s.fixture.layout;
    fixture["address"] = s.fixture.address;
    fixture["count"] = s.fixture.count;

    writeColor(out["startupColor"].to<JsonObject>(), s.startupColor);

    JsonArray fades = out["fades"].to<JsonArray>();
    for (const auto& fade : s.fades) writeFade(fades.add<JsonObject>(), fade);

    JsonArray kfAnims = out["keyframeAnimations"].to<JsonArray>();
    for (const auto& anim : s.keyframeAnimations)
        writeKeyframeAnimation(kfAnims.add<JsonObject>(), anim);

    JsonArray schedule = out["schedule"].to<JsonArray>();
    for (const auto& entry : s.schedule) {
        JsonObject e = schedule.add<JsonObject>();
        e["enabled"] = entry.enabled;
        e["time"] = formatTimeOfDay(entry.secondsOfDay).substr(0, 5);
        JsonArray days = e["days"].to<JsonArray>();
        for (unsigned d = 0; d < 7; ++d)
            if (entry.weekdays & (1u << d)) days.add(kDayKeys[d]);
        e["fade"] = entry.fadeIndex;
    }
}

bool readSettings(JsonObjectConst in, Settings& s, std::string& error)
{
    JsonVariantConst node = in["node"];
    if (!node.isNull()) {
        if (node["ip"].is<const char*>() &&
            !Ipv4::parse(node["ip"].as<const char*>(), s.node.ip))
            return fail(error, "node.ip must be a dotted IPv4 address");
        if (!readInt(node["universe"], 0, kMaxPortAddress, s.node.universe))
            return fail(error, "node.universe must be 0-32767");
    }

    JsonVariantConst fixture = in["fixture"];
    if (!fixture.isNull()) {
        if (fixture["layout"].is<const char*>())
            s.fixture.layout = fixture["layout"].as<const char*>();
        if (!readInt(fixture["address"], 1, 512, s.fixture.address) ||
            !readInt(fixture["count"], 1, 512, s.fixture.count))
            return fail(error, "fixture address/count out of range");
    }

    if (!in["startupColor"].isNull() &&
        !readColor(in["startupColor"], s.startupColor))
        return fail(error, "startupColor: color object expected");

    if (!in["keyframeAnimations"].isNull()) {
        JsonArrayConst anims = in["keyframeAnimations"];
        if (anims.isNull()) return fail(error, "keyframeAnimations: array");
        if (anims.size() > kMaxKeyframeAnimations)
            return fail(error, "too many keyframe animations");
        s.keyframeAnimations.clear();
        for (JsonVariantConst item : anims) {
            KeyframeAnimation anim;
            if (!readKeyframeAnimation(item, anim, error)) return false;
            s.keyframeAnimations.push_back(anim);
        }
    }

    if (!in["fades"].isNull()) {
        JsonArrayConst fades = in["fades"];
        if (fades.isNull()) return fail(error, "fades: array expected");
        if (fades.size() > kMaxFades) return fail(error, "too many fades");
        s.fades.clear();
        for (JsonVariantConst item : fades) {
            Fade fade;
            if (!readFade(item, fade, error)) return false;
            s.fades.push_back(std::move(fade));
        }
    }

    if (!in["schedule"].isNull()) {
        JsonArrayConst schedule = in["schedule"];
        if (schedule.isNull()) return fail(error, "schedule: array expected");
        if (schedule.size() > kMaxScheduleEntries)
            return fail(error, "too many schedule entries");
        s.schedule.clear();
        for (JsonVariantConst item : schedule) {
            ScheduleEntry entry;
            if (item["enabled"].is<bool>())
                entry.enabled = item["enabled"].as<bool>();
            if (!parseTimeOfDay(item["time"].as<const char*>(),
                                entry.secondsOfDay))
                return fail(error, "schedule time must be HH:MM");
            if (item["days"].is<JsonArrayConst>()) {
                entry.weekdays = 0;
                for (JsonVariantConst day : item["days"].as<JsonArrayConst>())
                    for (unsigned d = 0; d < 7; ++d)
                        if (day == kDayKeys[d]) entry.weekdays |= 1u << d;
            }
            if (!readInt(item["fade"], 0, 0xFFFF, entry.fadeIndex))
                return fail(error, "schedule fade must be an index");
            s.schedule.push_back(entry);
        }
    }
    return true;
}

void writeNode(JsonObject out, const ArtNetNode& node)
{
    out["ip"] = node.ip.toString();
    out["shortName"] = node.shortName;
    out["longName"] = node.longName;
    out["report"] = node.report;
    char text[18];
    std::snprintf(text, sizeof text, "%u.%u", unsigned(node.firmware >> 8),
                  unsigned(node.firmware & 0xFF));
    out["firmware"] = text;
    std::snprintf(text, sizeof text, "0x%04X", unsigned(node.oem));
    out["oem"] = text;
    out["net"] = node.net;
    out["subNet"] = node.subNet;
    JsonArray outputs = out["universes"].to<JsonArray>();
    for (uint16_t universe : node.outputs) outputs.add(universe);
    if (node.hasMac) {
        const auto& m = node.mac;
        std::snprintf(text, sizeof text, "%02X:%02X:%02X:%02X:%02X:%02X",
                      m[0], m[1], m[2], m[3], m[4], m[5]);
        out["mac"] = text;
    }
}

} // namespace auto_artnet
