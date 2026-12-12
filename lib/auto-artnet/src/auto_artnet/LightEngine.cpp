#include "LightEngine.h"

namespace auto_artnet {

void LightEngine::setStatic(const Color& color)
{
    mode_ = Mode::Static;
    color_ = color;
    progress_ = 1000;
}

void LightEngine::startFade(const Fade& fade, uint32_t nowMs,
                            uint32_t elapsedMs)
{
    fade_ = fade;
    durationMs_ = fade.seconds * 1000u;
    // Store the start shifted back, so update() handles both cases.
    startMs_ = nowMs - elapsedMs;
    elapsedMs_ = elapsedMs;
    mode_ = Mode::Fading;
    update(nowMs);
}

const Color& LightEngine::update(uint32_t nowMs)
{
    if (mode_ != Mode::Fading) return color_;
    // Unsigned difference stays correct across the millis() wrap.
    elapsedMs_ = nowMs - startMs_;
    if (elapsedMs_ >= durationMs_) {
        setStatic(fade_.to);
        return color_;
    }
    color_ = lerp(fade_.from, fade_.to, elapsedMs_, durationMs_);
    progress_ = uint32_t(uint64_t(elapsedMs_) * 1000 / durationMs_);
    return color_;
}

uint32_t LightEngine::remainingMs() const
{
    return mode_ == Mode::Fading ? durationMs_ - elapsedMs_ : 0;
}

} // namespace auto_artnet
