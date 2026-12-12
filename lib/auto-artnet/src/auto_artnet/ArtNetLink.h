#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "ArtNetProtocol.h"
#include "DmxUniverse.h"
#include "Platform.h"

namespace auto_artnet {

// Where DMX frames go. AIR2DMX in hotspot mode: 2.0.0.1 (unicast) or
// 2.255.255.255; on a router network: its IP or the subnet broadcast.
struct NodeTarget {
    Ipv4 ip = Ipv4::of(2, 255, 255, 255);
    uint16_t universe = 0;  // 15-bit Art-Net Port-Address
};

// Art-Net has no acknowledgement, so "connected" means the target
// answered an ArtPoll recently.
enum class LinkState : uint8_t {
    Searching,  // no ArtPollReply from the target yet
    Online,     // target replied within kNodeTimeoutMs
    Lost,       // target replied before, but not recently
};
const char* toString(LinkState state);

struct SeenNode {
    ArtNetNode info;
    uint32_t lastSeenMs = 0;
};

struct LinkTiming {
    uint32_t minFrameMs = 25;     // at most 40 frames/s on changes
    uint32_t keepAliveMs = 1000;  // resend unchanged data (spec: 1 s)
    uint32_t pollMs = 3000;       // ArtPoll interval (spec: 2.5-3 s)
    uint32_t nodeTimeoutMs = 10000;
};

// Sends one universe to one node and keeps a table of discovered nodes.
class ArtNetLink {
public:
    static constexpr std::size_t kMaxNodes = 8;

    ArtNetLink(IUdpSocket& socket, IClock& clock, LinkTiming timing = {});

    void setTarget(const NodeTarget& target);
    const NodeTarget& target() const { return target_; }
    void setPollAddress(const Ipv4& broadcast) { pollAddress_ = broadcast; }

    // Copies the frame; it is sent on the next loop() if it changed.
    void setFrame(const DmxUniverse& frame);
    // Sends an ArtPoll on the next loop() instead of waiting.
    void requestPoll() { pollDue_ = true; }

    void loop();

    LinkState state() const;
    // Discovered node that matches the target, or nullptr.
    const SeenNode* targetNode() const;
    const std::vector<SeenNode>& nodes() const { return nodes_; }
    uint32_t framesSent() const { return framesSent_; }
    uint32_t sendErrors() const { return sendErrors_; }
    const DmxUniverse& frame() const { return frame_; }

private:
    void receiveReplies(uint32_t now);
    void remember(const ArtNetNode& node, uint32_t now);
    void sendPoll(uint32_t now);
    void sendFrame(uint32_t now);

    IUdpSocket& socket_;
    IClock& clock_;
    LinkTiming timing_;
    NodeTarget target_;
    Ipv4 pollAddress_ = Ipv4::of(255, 255, 255, 255);
    DmxUniverse frame_;
    std::vector<SeenNode> nodes_;
    std::array<uint8_t, kArtDmxMaxSize> buffer_{};
    bool started_ = false;
    bool dirty_ = true;
    bool pollDue_ = true;
    uint32_t lastFrameMs_ = 0;
    uint32_t lastPollMs_ = 0;
    uint8_t sequence_ = 0;
    uint32_t framesSent_ = 0;
    uint32_t sendErrors_ = 0;
};

} // namespace auto_artnet
