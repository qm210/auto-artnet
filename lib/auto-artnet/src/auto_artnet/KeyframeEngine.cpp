#include "KeyframeEngine.h"

namespace auto_artnet {

void KeyframeEngine::setAnimation(const KeyframeAnimation& anim)
{
    anim_ = anim;
    speed_ = 1.0f;
    playing_ = false;
    done_ = false;
    paused_ = false;
    effectiveMs_ = 0;
    startMs_ = 0;

    // Ensure at least 2 frames for interpolation
    if (anim_.frames.size() < 2) {
        if (anim_.frames.size() == 1) {
            anim_.frames.push_back(anim_.frames[0]);
        } else {
            // Empty animation
            Color empty;
            anim_.frames.push_back({0, empty});
            anim_.frames.push_back({0, empty});
        }
    }

    color_ = anim_.frames.front().color;
}

uint32_t KeyframeEngine::totalDurationMs() const
{
    if (anim_.frames.empty()) return 0;
    return anim_.frames.back().time * 1000u;
}

void KeyframeEngine::start(uint32_t nowMs)
{
    playing_ = true;
    paused_ = false;
    done_ = false;
    effectiveMs_ = 0;
    startMs_ = nowMs;
    color_ = anim_.frames.front().color;
}

void KeyframeEngine::pause()
{
    paused_ = true;
}

void KeyframeEngine::resume(uint32_t nowMs)
{
    paused_ = false;
    // Adjust startMs so effectiveMs_ is preserved
    if (speed_ > 0) {
        startMs_ = nowMs - (uint32_t)(effectiveMs_ / speed_);
    }
}

void KeyframeEngine::setSpeed(float mult)
{
    if (mult <= 0) return;
    if (mult != speed_) {
        speed_ = mult;
        // Adjust startMs to keep effectiveMs_ consistent
        if (playing_ && !paused_) {
            startMs_ = (uint32_t)(
                effectiveMs_ > 0 ? effectiveMs_ / speed_
                : 0);
        }
    }
}

const Color& KeyframeEngine::color() const
{
    return color_;
}

uint32_t KeyframeEngine::elapsedMs() const
{
    return effectiveMs_;
}

bool KeyframeEngine::done() const
{
    return done_;
}

bool KeyframeEngine::playing() const
{
    return playing_ && !paused_;
}

uint32_t KeyframeEngine::progress() const
{
    uint32_t total = totalDurationMs();
    if (total == 0) return 1000;
    return uint32_t(uint64_t(effectiveMs_) * 1000 / total);
}

void KeyframeEngine::update(uint32_t nowMs)
{
    if (!playing_ || paused_) {
        done_ = false;
        return;
    }

    // Wall-clock time since start
    uint32_t wallMs = nowMs - startMs_;

    // Apply speed: animation progresses speed times faster/slower
    uint32_t effectiveMs = (uint32_t)(wallMs * speed_);

    uint32_t totalDur = totalDurationMs();
    if (totalDur == 0) {
        effectiveMs_ = 0;
        done_ = true;
        return;
    }

    if (anim_.loopMode == LoopMode::Loop) {
        effectiveMs_ = effectiveMs % totalDur;
        done_ = false;
    } else if (anim_.loopMode == LoopMode::Reverse) {
        uint32_t cycle = 2 * totalDur;
        uint32_t pos = effectiveMs % cycle;
        if (pos >= totalDur) {
            effectiveMs_ = 2 * totalDur - pos;
        } else {
            effectiveMs_ = pos;
        }
        done_ = false;
    } else {
        // Once
        if (effectiveMs >= totalDur) {
            effectiveMs_ = totalDur;
            done_ = true;
        } else {
            effectiveMs_ = effectiveMs;
            done_ = false;
        }
    }

    updateColor(effectiveMs_);
}

void KeyframeEngine::updateColor(uint32_t elapsedMs)
{
    const auto& frames = anim_.frames;
    if (frames.size() < 2) {
        color_ = frames[0].color;
        return;
    }

    // Find the two keyframes bracketing elapsedMs
    size_t i = 0;
    for (size_t j = 0; j + 1 < frames.size(); ++j) {
        uint32_t t1 = frames[j + 1].time * 1000u;
        if (elapsedMs < t1) {
            i = j;
            break;
        }
        if (j == frames.size() - 2) {
            i = j;
        }
    }

    uint32_t t0 = frames[i].time * 1000u;
    uint32_t t1 = frames[i + 1].time * 1000u;

    if (t0 == t1) {
        color_ = frames[i].color;
        return;
    }

    if (frames[i].nextMode == Interpolation::Hold) {
        color_ = frames[i].color;
        return;
    }

    uint32_t duration = t1 - t0;
    uint32_t done = elapsedMs - t0;
    if (done > duration) done = duration;

    color_ = lerp(frames[i].color, frames[i + 1].color, done, duration);
}

} // namespace auto_artnet
