#include "App.h"

namespace auto_artnet {

App::App(IUdpSocket& socket, IClock& clock, ISettingsStore& store,
        IHost& host)
    : clock_(clock), store_(store), host_(host), link_(socket, clock)
{
}

void App::begin()
{
    settings_ = defaultSettings();
    std::string json, error;
    if (store_.load(json) && !settingsFromJson(json, settings_, error)) {
        // Corrupt or outdated file: keep running on defaults.
        settings_ = defaultSettings();
    }
    applySettings();
    engine_.setStatic(settings_.startupColor);
    kfEngine_.setAnimation(KeyframeAnimation{});
}

void App::applySettings()
{
    link_.setTarget(settings_.node);
    // Re-render everything: the old patch may have left channels lit.
    frame_.clear();
    scheduler_.reset();
}

bool App::updateSettings(const std::string& json, std::string& error)
{
    Settings next = settings_;
    if (!settingsFromJson(json, next, error)) return false;
    if (!store_.save(settingsToJson(next))) {
        error = "could not save settings";
        return false;
    }
    settings_ = std::move(next);
    applySettings();
    return true;
}

void App::setColor(const Color& color)
{
    engine_.setStatic(color);
    kfEngine_.setAnimation(KeyframeAnimation{});
    activeEntry_ = -1;
}

void App::runFade(const Fade& fade)
{
    engine_.setStatic(settings_.startupColor);
    engine_.startFade(fade, clock_.millis());
    kfEngine_.setAnimation(KeyframeAnimation{});
    activeEntry_ = -1;
}

void App::runKeyframeAnimation(const KeyframeAnimation& anim)
{
    kfEngine_.setAnimation(anim);
    kfEngine_.start(clock_.millis());
    engine_.setStatic(settings_.startupColor);
    activeEntry_ = -1;
}

void App::stopAnimation()
{
    kfEngine_.setAnimation(KeyframeAnimation{});
}

void App::updateAnimation(uint32_t now)
{
    const auto& kfAnims = settings_.keyframeAnimations;
    // Don't check anim_ — it may be a temporary from runKeyframeAnimation
    // with 1 frame (the empty constructor). Real animations have ≥2 frames.
    const auto& frames = kfEngine_.anim().frames;
    if (frames.size() < 2) {
        kfEngine_.update(now);
        return;
    }
    kfEngine_.update(now);

    // If the keyframe animation is running, use its output color.
    if (kfEngine_.playing()) {
        engine_.setStatic(kfEngine_.color());
    } else if (kfEngine_.done()) {
        // Once mode finished — stay on final color
        engine_.setStatic(kfEngine_.color());
    }
}

void App::loop()
{
    const uint32_t now = clock_.millis();

    LocalTime local;
    ScheduleHit hit;
    if (clock_.localTime(local) &&
        scheduler_.poll(settings_.schedule, settings_.fades, local, hit)) {
        const auto& entry = settings_.schedule[hit.entry];
        engine_.setStatic(settings_.startupColor);
        engine_.startFade(settings_.fades[entry.fadeIndex], now,
                          hit.lateSeconds * 1000u);
        kfEngine_.setAnimation(KeyframeAnimation{});
        activeEntry_ = int(hit.entry);
    }

    updateAnimation(now);

    const Color& color = engine_.update(now);
    if (engine_.mode() == LightEngine::Mode::Static) activeEntry_ = -1;
    renderColor(settings_.fixture, color, frame_);
    link_.setPollAddress(host_.broadcastAddress());
    link_.setFrame(frame_);
    link_.loop();
}

HttpResponse App::handleHttp(const HttpRequest& request)
{
    return handleWebRequest(*this, request);
}

} // namespace auto_artnet
