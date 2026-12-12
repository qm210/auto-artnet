#include "WebApi.h"

#include <ArduinoJson.h>

#include "App.h"
#include "JsonCodec.h"
#include "WebUiPage.h"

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
    return message(404, "not found");
}

} // namespace auto_artnet
