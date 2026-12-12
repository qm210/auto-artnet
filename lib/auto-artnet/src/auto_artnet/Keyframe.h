#pragma once

#include <string>
#include <vector>

#include "Color.h"

namespace auto_artnet {

// Interpolation between two keyframes.
enum class Interpolation : uint8_t {
    Linear,   // smooth lerp (default)
    Hold,     // snap to previous color at end, hold until next
};

// Loop behavior for the animation as a whole.
enum class LoopMode : uint8_t {
    Once,     // play once, stop at end
    Loop,     // restart from beginning when done
    Reverse,  // play forward, then backward, then repeat
};

// A single point on the animation timeline with a color.
struct Keyframe {
    uint32_t time = 0;           // seconds from animation start
    Color color;
    Interpolation nextMode = Interpolation::Linear;  // how to the *next* frame
};

// A sequence of keyframes that can be played back, looped, and speed-adjusted.
struct KeyframeAnimation {
    std::string name;
    std::vector<Keyframe> frames;
    Interpolation defaultInterpolation = Interpolation::Linear;
    LoopMode loopMode = LoopMode::Once;
    float speedMultiplier = 1.0f;   // 0.5 = 2x speed, 2.0 = half speed
};

} // namespace auto_artnet
