#pragma once

#include <cstdint>
#include <string>

#include "Color.h"

namespace auto_artnet {

constexpr uint32_t kMaxFadeSeconds = 24 * 3600;

// A named transition from one color to another over `seconds`.
struct Fade {
    std::string name;
    Color from;
    Color to;
    uint32_t seconds = 10;
};

// Decides the current output color: either a static color or a running
// fade. After a fade ends, its `to` color stays as the static color.
class LightEngine {
public:
    enum class Mode : uint8_t { Static, Fading };

    void setStatic(const Color& color);
    // `elapsedMs` > 0 starts in the middle, e.g. when resuming a fade
    // that was scheduled while the controller was off.
    void startFade(const Fade& fade, uint32_t nowMs, uint32_t elapsedMs = 0);
    // Advances the fade; call every loop.
    const Color& update(uint32_t nowMs);

    Mode mode() const { return mode_; }
    const Color& color() const { return color_; }
    const Fade& fade() const { return fade_; }
    // Fade progress in per mille (0...1000), 1000 when static.
    uint32_t progress() const { return progress_; }
    uint32_t remainingMs() const;

private:
    Mode mode_ = Mode::Static;
    Color color_;
    Fade fade_;
    uint32_t startMs_ = 0;
    uint32_t durationMs_ = 0;
    uint32_t elapsedMs_ = 0;
    uint32_t progress_ = 1000;
};

} // namespace auto_artnet
