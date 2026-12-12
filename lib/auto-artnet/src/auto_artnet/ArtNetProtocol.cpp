#include "ArtNetProtocol.h"

#include <cstring>

namespace auto_artnet {

namespace {

constexpr uint8_t kProtocolVersion = 14;
constexpr char kId[8] = {'A', 'r', 't', '-', 'N', 'e', 't', 0};

// ArtPollReply field offsets (Art-Net 4 specification).
constexpr std::size_t kReplyIp = 10;
constexpr std::size_t kReplyVersion = 16;
constexpr std::size_t kReplyNet = 18;
constexpr std::size_t kReplySubNet = 19;
constexpr std::size_t kReplyOem = 20;
constexpr std::size_t kReplyShortName = 26;   // 18 bytes
constexpr std::size_t kReplyLongName = 44;    // 64 bytes
constexpr std::size_t kReplyReport = 108;     // 64 bytes
constexpr std::size_t kReplyPortCount = 172;  // big endian
constexpr std::size_t kReplyPortTypes = 174;
constexpr std::size_t kReplySwOut = 190;
constexpr std::size_t kReplyMac = 201;
constexpr std::size_t kReplyMinimum = kReplySwOut + 4;

std::string fixedString(const uint8_t* data, std::size_t size)
{
    std::size_t length = 0;
    while (length < size && data[length]) ++length;
    std::string text(reinterpret_cast<const char*>(data), length);
    // Keep the JSON/UI safe from control characters.
    for (char& c : text)
        if (static_cast<unsigned char>(c) < 0x20) c = ' ';
    return text;
}

void writeHeader(uint8_t* out, uint16_t opCode)
{
    std::memcpy(out, kId, sizeof kId);
    out[8] = opCode & 0xFF;  // OpCode is little endian
    out[9] = opCode >> 8;
    out[10] = 0;             // ProtVer is big endian
    out[11] = kProtocolVersion;
}

} // namespace

uint16_t artNetOpCode(const uint8_t* data, std::size_t length)
{
    if (!data || length < 10 || std::memcmp(data, kId, sizeof kId))
        return 0;
    return uint16_t(data[8] | data[9] << 8);
}

std::size_t encodeArtDmx(uint8_t* out, std::size_t capacity,
                         uint16_t portAddress, uint8_t sequence,
                         const uint8_t* slots, uint16_t count)
{
    if (count > kDmxSlots) count = kDmxSlots;
    // Data length must be even and at least 2.
    uint16_t length = count < 2 ? 2 : count;
    if (length & 1) ++length;
    const std::size_t total = kArtDmxHeaderSize + length;
    if (!out || capacity < total) return 0;

    writeHeader(out, kOpDmx);
    out[12] = sequence;                   // 0 disables reordering
    out[13] = 0;                          // Physical
    out[14] = portAddress & 0xFF;         // SubUni
    out[15] = (portAddress >> 8) & 0x7F;  // Net
    out[16] = length >> 8;                // big endian
    out[17] = length & 0xFF;
    std::memset(out + kArtDmxHeaderSize, 0, length);
    if (slots) std::memcpy(out + kArtDmxHeaderSize, slots, count);
    return total;
}

std::size_t encodeArtPoll(uint8_t* out, std::size_t capacity)
{
    if (!out || capacity < kArtPollSize) return 0;
    writeHeader(out, kOpPoll);
    out[12] = 0;  // Flags: replies only on request, no diagnostics
    out[13] = 0;  // DiagPriority
    return kArtPollSize;
}

bool parseArtPollReply(const uint8_t* data, std::size_t length,
                       ArtNetNode& node)
{
    if (artNetOpCode(data, length) != kOpPollReply ||
        length < kReplyMinimum)
        return false;

    ArtNetNode parsed;
    const uint8_t* ip = data + kReplyIp;
    parsed.ip = Ipv4::of(ip[0], ip[1], ip[2], ip[3]);
    parsed.firmware =
        uint16_t(data[kReplyVersion] << 8 | data[kReplyVersion + 1]);
    parsed.net = data[kReplyNet] & 0x7F;
    parsed.subNet = data[kReplySubNet] & 0x0F;
    parsed.oem = uint16_t(data[kReplyOem] << 8 | data[kReplyOem + 1]);
    parsed.shortName = fixedString(data + kReplyShortName, 18);
    parsed.longName = fixedString(data + kReplyLongName, 64);
    parsed.report = fixedString(data + kReplyReport, 64);

    unsigned ports = data[kReplyPortCount + 1];
    if (ports > 4) ports = 4;
    const uint16_t base = uint16_t(parsed.net << 8 | parsed.subNet << 4);
    for (unsigned i = 0; i < ports; ++i) {
        // PortTypes bit 7: port outputs DMX from the network. Some
        // simple nodes leave PortTypes at 0, so count those as well.
        if (data[kReplyPortTypes + i] & 0x80 || !data[kReplyPortTypes + i])
            parsed.outputs.push_back(
                uint16_t(base | (data[kReplySwOut + i] & 0x0F)));
    }
    if (length >= kReplyMac + 6) {
        std::memcpy(parsed.mac.data(), data + kReplyMac, 6);
        parsed.hasMac = true;
    }
    node = std::move(parsed);
    return true;
}

} // namespace auto_artnet
