#include "WebApi.h"

#include <ArduinoJson.h>

#include "App.h"
#include "JsonCodec.h"
#include "WebUiPage.h"

// Extern declarations for boot state (set by main.cpp)
extern uint8_t g_active_slot;
extern uint8_t g_upload_slot;
extern uint16_t g_boot_counter;
extern bool g_wifi_connected;
extern void (*g_restart_fn)();

namespace auto_artnet {

namespace {

HttpResponse json(int status, const JsonDocument& doc)
{
    HttpResponse response;
    response.status = status;
    serializeJson(doc, response.body);
    return response;
}

HttpResponse message(int status, const std::string& text)
{
    JsonDocument doc;
    doc[status < 400 ? "ok" : "error"] = text;
    return json(status, doc);
}

HttpResponse state(App& app)
{
    JsonDocument doc;

    const HostStatus host = app.host().status();
    JsonObject h = doc["host"].to<JsonObject>();
    h["platform"] = host.platform;
    h["hostname"] = host.hostname;
    h["ip"] = host.localIp;
    h["networkUp"] = host.networkUp;
    if (host.hasRssi) h["rssi"] = host.rssi;
    h["uptimeS"] = app.clock().millis() / 1000;

    LocalTime local;
    const bool synced = app.clock().localTime(local);
    JsonObject clock = doc["clock"].to<JsonObject>();
    clock["synced"] = synced;
    if (synced) {
        clock["time"] = formatTimeOfDay(local.secondsOfDay);
        clock["weekday"] = local.weekday;
        std::size_t entry = 0;
        uint32_t inSeconds = 0;
        if (nextStart(app.settings().schedule, local, entry, inSeconds)) {
            JsonObject next = doc["nextRun"].to<JsonObject>();
            next["entry"] = entry;
            next["inSeconds"] = inSeconds;
        }
    }

    const ArtNetLink& link = app.link();
    JsonObject l = doc["link"].to<JsonObject>();
    l["state"] = toString(link.state());
    l["target"] = link.target().ip.toString();
    l["universe"] = link.target().universe;
    l["framesSent"] = link.framesSent();
    l["sendErrors"] = link.sendErrors();
    const uint32_t now = app.clock().millis();
    if (const SeenNode* node = link.targetNode()) {
        JsonObject n = l["node"].to<JsonObject>();
        writeNode(n, node->info);
        n["ageMs"] = now - node->lastSeenMs;
    }
    JsonArray nodes = doc["nodes"].to<JsonArray>();
    for (const auto& seen : link.nodes()) {
        JsonObject n = nodes.add<JsonObject>();
        writeNode(n, seen.info);
        n["ageMs"] = now - seen.lastSeenMs;
    }

    const LightEngine& engine = app.engine();
    const KeyframeEngine& kf = app.kfEngine();
    JsonObject out = doc["output"].to<JsonObject>();
    const bool fading = engine.mode() == LightEngine::Mode::Fading;
    out["mode"] = fading ? "fade" : "static";
    writeColor(out["color"].to<JsonObject>(), engine.color());
    if (fading) {
        JsonObject f = out["fade"].to<JsonObject>();
        f["name"] = engine.fade().name;
        f["progress"] = engine.progress() / 10.0;
        f["remainingS"] = (engine.remainingMs() + 999) / 1000;
        if (app.activeEntry() >= 0) f["entry"] = app.activeEntry();
    }
    const auto& kfFrames = kf.anim().frames;
    if (kfFrames.size() >= 2) {
        JsonObject k = out["keyframe"].to<JsonObject>();
        k["playing"] = kf.playing();
        k["done"] = kf.done();
        k["elapsedS"] = kf.elapsedMs() / 1000;
        k["progress"] = kf.progress();
        k["speed"] = kf.speed();
        k["totalS"] = kf.totalDurationMs() / 1000;
        k["firstFrame"] = kfFrames.front().time;
        k["lastFrame"] = kfFrames.back().time;
    }
    JsonArray presets = doc["fixturePresets"].to<JsonArray>();
    for (const auto& preset : kFixturePresets) {
        JsonObject item = presets.add<JsonObject>();
        item["name"] = preset.name;
        item["layout"] = preset.layout;
    }
    return json(200, doc);
}

HttpResponse postColor(App& app, const std::string& body)
{
    JsonDocument doc;
    Color color = app.engine().color();
    if (deserializeJson(doc, body) || !readColor(doc.as<JsonVariantConst>(),
                                                 color))
        return message(400, "expected a color object");
    app.setColor(color);
    return message(200, "color set");
}

HttpResponse postFade(App& app, const std::string& body)
{
    JsonDocument doc;
    if (deserializeJson(doc, body) || !doc.is<JsonObjectConst>())
        return message(400, "expected a fade object");
    const auto& fades = app.settings().fades;
    if (doc["index"].is<unsigned>()) {
        const unsigned index = doc["index"].as<unsigned>();
        if (index >= fades.size()) return message(404, "no such fade");
        app.runFade(fades[index]);
        return message(200, "fade started");
    }
    Fade fade;
    fade.name = "Manual fade";
    std::string error;
    if (!readFade(doc.as<JsonVariantConst>(), fade, error))
        return message(400, error);
    app.runFade(fade);
    return message(200, "fade started");
}

HttpResponse postKeyframeAnimation(App& app, const std::string& body)
{
    JsonDocument doc;
    if (deserializeJson(doc, body) || !doc.is<JsonObjectConst>())
        return message(400, "expected a keyframe animation object");
    std::string error;
    KeyframeAnimation anim;
    if (!readKeyframeAnimation(doc.as<JsonVariantConst>(), anim, error))
        return message(400, error);
    if (anim.frames.size() < 2)
        return message(400, "need at least 2 keyframes");
    app.runKeyframeAnimation(anim);
    return message(200, "keyframe animation started");
}

HttpResponse postStopAnimation(App& app)
{
    app.stopAnimation();
    return message(200, "animation stopped");
}

// ── System endpoints (A/B firmware) ──────────────────────────
HttpResponse systemStatus()
{
    JsonDocument doc;
    doc["activeSlot"] = g_active_slot;
    doc["uploadSlot"] = g_upload_slot;
    doc["bootCounter"] = g_boot_counter;
    doc["wifiConnected"] = g_wifi_connected;
    return json(200, doc);
}

HttpResponse systemSwitchSlot()
{
    // Swap active slot
    g_active_slot = 1 - g_active_slot;
    // Reset boot counter
    g_boot_counter = 0;
    // Trigger restart
    if (g_restart_fn) g_restart_fn();
    return message(200, "switching slot");
}

HttpResponse systemSwapUpload()
{
    // Swap active and upload slots
    uint8_t temp = g_active_slot;
    g_active_slot = g_upload_slot;
    g_upload_slot = temp;
    // Reset boot counter
    g_boot_counter = 0;
    if (g_restart_fn) g_restart_fn();
    return message(200, "swapped active/upload slots");
}

HttpResponse systemFactoryReset()
{
    // Note: Full factory reset would require access to SettingsStore
    // For now, just reboot (settings preserved in NVS)
    if (g_restart_fn) g_restart_fn();
    return message(200, "factory reset - rebooting");
}

} // namespace

HttpResponse handleWebRequest(App& app, const HttpRequest& request)
{
    const std::string& m = request.method;
    const std::string& p = request.path;

    if (p == "/" || p == "/index.html") {
        if (m != "GET") return message(405, "method not allowed");
        HttpResponse page;
        page.contentType = "text/html; charset=utf-8";
        page.staticBody = kWebUiPage;
        page.staticLength = kWebUiPageLength;
        return page;
    }
    if (p == "/api/state" && m == "GET") return state(app);
    if (p == "/api/config" && m == "GET") {
        HttpResponse response;
        response.body = settingsToJson(app.settings());
        return response;
    }
    if (p == "/api/config" && m == "PUT") {
        std::string error;
        if (!app.updateSettings(request.body, error))
            return message(400, error);
        return message(200, "settings saved");
    }
    if (p == "/api/color" && m == "POST") return postColor(app, request.body);
    if (p == "/api/fade" && m == "POST") return postFade(app, request.body);
    if (p == "/api/keyframe" && m == "POST")
        return postKeyframeAnimation(app, request.body);
    if (p == "/api/stop" && m == "POST")
        return postStopAnimation(app);
    if (p == "/api/discover" && m == "POST") {
        app.discover();
        return message(200, "ArtPoll sent");
    }
    // System endpoints
    if (p == "/api/system/status" && m == "GET") return systemStatus();
    if (p == "/api/system/switch" && m == "POST") return systemSwitchSlot();
    if (p == "/api/system/swap-upload" && m == "POST") return systemSwapUpload();
    if (p == "/api/system/factory-reset" && m == "POST") return systemFactoryReset();
    return message(404, "not found");
}

} // namespace auto_artnet
