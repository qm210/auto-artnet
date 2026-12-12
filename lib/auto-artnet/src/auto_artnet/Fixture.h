#pragma once

#include <cstdint>
#include <string>

#include "Color.h"
#include "DmxUniverse.h"

namespace auto_artnet {

// A fixture's DMX channel order as one letter per channel:
//   R G B A W U  emitter levels (U = UV)
//   D            master dimmer, always 255
//   -            unused / strobe "open", always 0
// "RGBWAU" is the Fun Generation SePar Hex 6-channel mode,
// "DRGBWAU-" its 8-channel mode (dimmer first, strobe last).
struct FixturePreset {
    const char* name;
    const char* layout;
};

constexpr FixturePreset kFixturePresets[] = {
    {"SePar Hex 6ch (R G B W A UV)", "RGBWAU"},
    {"SePar Hex 8ch (Dim R G B W A UV Strobe)", "DRGBWAU-"},
    {"RGBAW+UV generic 6ch", "RGBAWU"},
    {"RGB 3ch", "RGB"},
};

constexpr std::size_t kMaxLayoutChannels = 32;

// Patch of `count` identical fixtures starting at DMX `address`,
// one directly after another.
struct FixturePatch {
    std::string layout = "RGBWAU";
    uint16_t address = 1;
    uint16_t count = 1;
};

// Returns an error message, or nullptr if the patch fits the universe.
const char* validatePatch(const FixturePatch& patch);

// Writes the color into all patched fixtures. Invalid patches write
// nothing and return false.
bool renderColor(const FixturePatch& patch, const Color& color,
                 DmxUniverse& universe);

} // namespace auto_artnet
