#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace auto_artnet {

// The emitter colors of an RGBAW+UV fixture (e.g. Fun Generation SePar
// Hex). Order here is logical only; DMX order comes from FixtureLayout.
enum class Emitter : uint8_t { Red, Green, Blue, Amber, White, Uv };
constexpr std::size_t kEmitterCount = 6;

// JSON / UI keys, indexed by Emitter.
constexpr const char* kEmitterKeys[kEmitterCount] = {
    "r", "g", "b", "a", "w", "uv"};

struct Color {
    std::array<uint8_t, kEmitterCount> levels{};

    uint8_t operator[](Emitter e) const { return levels[size_t(e)]; }
    uint8_t& operator[](Emitter e) { return levels[size_t(e)]; }
    bool operator==(const Color& other) const
    {
        return levels == other.levels;
    }
    bool operator!=(const Color& other) const { return !(*this == other); }

    static Color rgbawu(uint8_t r, uint8_t g, uint8_t b, uint8_t a,
                        uint8_t w, uint8_t uv)
    {
        return Color{{r, g, b, a, w, uv}};
    }
};

// Linear blend, position = done / total (clamped to 0...1, rounded).
inline Color lerp(const Color& from, const Color& to, uint32_t done,
                  uint32_t total)
{
    if (total == 0 || done >= total) return to;
    Color out;
    for (std::size_t i = 0; i < kEmitterCount; ++i) {
        const int64_t a = from.levels[i], b = to.levels[i];
        const int64_t step = (b - a) * int64_t(done);
        // Round half away from zero so 0 -> 255 hits 128 at half time.
        const int64_t half = step >= 0 ? total / 2 : -int64_t(total / 2);
        out.levels[i] = uint8_t(a + (step + half) / int64_t(total));
    }
    return out;
}

} // namespace auto_artnet
