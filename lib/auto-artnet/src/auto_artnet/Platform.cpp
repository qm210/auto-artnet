#include "Platform.h"

#include <cstdio>

namespace auto_artnet {

std::string Ipv4::toString() const
{
    char text[16];
    std::snprintf(text, sizeof text, "%u.%u.%u.%u",
                  unsigned(octets[0]), unsigned(octets[1]),
                  unsigned(octets[2]), unsigned(octets[3]));
    return text;
}

bool Ipv4::parse(const std::string& text, Ipv4& out)
{
    Ipv4 parsed;
    std::size_t at = 0;
    for (unsigned part = 0; part < 4; ++part) {
        unsigned value = 0, digits = 0;
        while (at < text.size() && text[at] >= '0' && text[at] <= '9') {
            value = value * 10 + unsigned(text[at++] - '0');
            if (++digits > 3 || value > 255) return false;
        }
        if (!digits) return false;
        parsed.octets[part] = uint8_t(value);
        if (part < 3 && (at >= text.size() || text[at++] != '.'))
            return false;
    }
    if (at != text.size()) return false;
    out = parsed;
    return true;
}

} // namespace auto_artnet
