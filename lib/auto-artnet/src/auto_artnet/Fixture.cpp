#include "Fixture.h"

namespace auto_artnet {

namespace {

// Level for one layout letter; -1 for an unknown letter.
int channelLevel(char slot, const Color& c)
{
    switch (slot) {
    case 'R': return c[Emitter::Red];
    case 'G': return c[Emitter::Green];
    case 'B': return c[Emitter::Blue];
    case 'A': return c[Emitter::Amber];
    case 'W': return c[Emitter::White];
    case 'U': return c[Emitter::Uv];
    case 'D': return 255;
    case '-': return 0;
    default: return -1;
    }
}

} // namespace

const char* validatePatch(const FixturePatch& patch)
{
    const std::size_t width = patch.layout.size();
    if (width == 0 || width > kMaxLayoutChannels)
        return "fixture layout needs 1-32 channels";
    for (char slot : patch.layout)
        if (channelLevel(slot, Color{}) < 0)
            return "fixture layout may only use R G B A W U D -";
    if (patch.address < 1 || patch.address > kDmxSlots)
        return "fixture address must be 1-512";
    if (patch.count < 1) return "fixture count must be at least 1";
    const std::size_t last =
        patch.address + width * patch.count - 1;
    if (last > kDmxSlots) return "fixtures exceed DMX channel 512";
    return nullptr;
}

bool renderColor(const FixturePatch& patch, const Color& color,
                 DmxUniverse& universe)
{
    if (validatePatch(patch)) return false;
    uint16_t address = patch.address;
    for (uint16_t f = 0; f < patch.count; ++f)
        for (char slot : patch.layout)
            universe.set(address++, uint8_t(channelLevel(slot, color)));
    return true;
}

} // namespace auto_artnet
