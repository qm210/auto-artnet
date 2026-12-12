#pragma once

#include <cstdint>

#include "Color.h"
#include "Keyframe.h"

namespace auto_artnet {

// Plays back a KeyframeAnimation. The engine is updated each loop
// with the current millisecond timestamp; it returns the interpolated
// color and progress (0–1000). Supports loop and reverse modes.
class KeyframeEngine {
public:
    void setAnimation(const KeyframeAnimation& anim);
    void start(uint32_t nowMs);
    void pause();
    void resume(uint32_t nowMs);
    void setSpeed(float mult);
    void update(uint32_t nowMs);  // call each loop

    const Color& color() const;
    const KeyframeAnimation& anim() const { return anim_; }
    // Effective elapsed time into the animation (at speed 1.0).
    uint32_t elapsedMs() const;
    // True only in Once mode when the animation reaches the end.
    bool done() const;
    bool playing() const;
    float speed() const { return speed_; }
    // 0–1000, with 1000 meaning "at end / static".
    uint32_t progress() const;
    // Total duration of the animation at speed 1.0.
    uint32_t totalDurationMs() const;

private:
    void updateColor(uint32_t elapsedMs);

    KeyframeAnimation anim_;
    Color color_;
    uint32_t effectiveMs_ = 0;
    float speed_ = 1.0f;
    uint32_t startMs_ = 0;
    bool playing_ = false;
    bool done_ = false;
    bool paused_ = false;
};

} // namespace auto_artnet
