#pragma once

#include <string>

#include "ArtNetLink.h"
#include "KeyframeEngine.h"
#include "LightEngine.h"
#include "Platform.h"
#include "Scheduler.h"
#include "Settings.h"
#include "WebApi.h"

namespace auto_artnet {

// The complete controller, identical on ESP32-C3 and Windows. The
// platform main() creates the adapters, calls begin() once, then
// loop() continuously and forwards HTTP requests to handleHttp().
class App {
public:
    App(IUdpSocket& socket, IClock& clock, ISettingsStore& store,
        IHost& host);

    void begin();
    void loop();
    HttpResponse handleHttp(const HttpRequest& request);

    // Operations used by the web API (and available to main()).
    const Settings& settings() const { return settings_; }
    // Validates, persists and applies; false + error if rejected.
    bool updateSettings(const std::string& json, std::string& error);
    void setColor(const Color& color);
    void runFade(const Fade& fade);
    void runKeyframeAnimation(const KeyframeAnimation& anim);
    void stopAnimation();
    void discover() { link_.requestPoll(); }

    const ArtNetLink& link() const { return link_; }
    const LightEngine& engine() const { return engine_; }
    const KeyframeEngine& kfEngine() const { return kfEngine_; }
    IClock& clock() { return clock_; }
    IHost& host() { return host_; }
    // Index of the schedule entry that started the current fade, or -1.
    int activeEntry() const { return activeEntry_; }

private:
    void applySettings();
    void updateAnimation(uint32_t now);

    IClock& clock_;
    ISettingsStore& store_;
    IHost& host_;
    ArtNetLink link_;
    LightEngine engine_;
    KeyframeEngine kfEngine_;
    Scheduler scheduler_;
    Settings settings_;
    DmxUniverse frame_;
    int activeEntry_ = -1;
};

} // namespace auto_artnet
