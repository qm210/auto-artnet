#pragma once

// Art-Net 4 packet encoding / decoding. Pure functions, no I/O.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "DmxUniverse.h"
#include "Platform.h"

namespace auto_artnet {

constexpr uint16_t kArtNetPort = 6454;
constexpr uint16_t kOpPoll = 0x2000;
constexpr uint16_t kOpPollReply = 0x2100;
constexpr uint16_t kOpDmx = 0x5000;
constexpr std::size_t kArtDmxHeaderSize = 18;
constexpr std::size_t kArtDmxMaxSize = kArtDmxHeaderSize + kDmxSlots;
constexpr std::size_t kArtPollSize = 14;

// 15-bit Port-Address = Net (7 bit) : Sub-Net (4 bit) : Universe (4 bit).
// AIR2DMX factory default is 0 (Net 0, Sub-Net 0, Universe 0).
constexpr uint16_t kMaxPortAddress = 0x7FFF;

// OpCode of an Art-Net packet, or 0 if `data` is not Art-Net.
uint16_t artNetOpCode(const uint8_t* data, std::size_t length);

// Returns packet length, 0 if `capacity` is too small.
std::size_t encodeArtDmx(uint8_t* out, std::size_t capacity,
                         uint16_t portAddress, uint8_t sequence,
                         const uint8_t* slots, uint16_t count);

std::size_t encodeArtPoll(uint8_t* out, std::size_t capacity);

// The node properties shown in the web UI.
struct ArtNetNode {
    Ipv4 ip;
    std::string shortName;
    std::string longName;
    std::string report;           // NodeReport, e.g. "#0001 [0042] OK"
    uint16_t firmware = 0;
    uint16_t oem = 0;
    uint8_t net = 0;
    uint8_t subNet = 0;
    std::vector<uint16_t> outputs;  // Port-Addresses of output ports
    bool hasMac = false;
    std::array<uint8_t, 6> mac{};
};

// Parses an ArtPollReply. Accepts short replies from older nodes as
// long as the fields up to the port list are present.
bool parseArtPollReply(const uint8_t* data, std::size_t length,
                       ArtNetNode& node);

} // namespace auto_artnet
