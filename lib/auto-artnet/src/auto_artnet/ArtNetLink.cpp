#include "ArtNetLink.h"

#include <algorithm>

namespace auto_artnet {

const char* toString(LinkState state)
{
    switch (state) {
    case LinkState::Online: return "online";
    case LinkState::Lost: return "lost";
    default: return "searching";
    }
}

ArtNetLink::ArtNetLink(IUdpSocket& socket, IClock& clock,
                       LinkTiming timing)
    : socket_(socket), clock_(clock), timing_(timing)
{
}

void ArtNetLink::setTarget(const NodeTarget& target)
{
    if (target.ip != target_.ip || target.universe != target_.universe) {
        dirty_ = true;
        pollDue_ = true;
    }
    target_ = target;
}

void ArtNetLink::setFrame(const DmxUniverse& frame)
{
    if (std::equal(frame.data(), frame.data() + kDmxSlots, frame_.data()))
        return;
    frame_ = frame;
    dirty_ = true;
}

void ArtNetLink::loop()
{
    const uint32_t now = clock_.millis();
    receiveReplies(now);
    if (pollDue_ || now - lastPollMs_ >= timing_.pollMs) sendPoll(now);

    const uint32_t sinceFrame = now - lastFrameMs_;
    if (!started_ || (dirty_ && sinceFrame >= timing_.minFrameMs) ||
        sinceFrame >= timing_.keepAliveMs)
        sendFrame(now);
    started_ = true;
}

void ArtNetLink::receiveReplies(uint32_t now)
{
    uint8_t packet[600];
    Ipv4 sender;
    // Bounded so a flood of packets cannot stall the main loop.
    for (int i = 0; i < 16; ++i) {
        const int length = socket_.receive(packet, sizeof packet, sender);
        if (length <= 0) break;
        ArtNetNode node;
        if (!parseArtPollReply(packet, std::size_t(length), node)) continue;
        if (node.ip.isZero()) node.ip = sender;
        remember(node, now);
    }
}

void ArtNetLink::remember(const ArtNetNode& node, uint32_t now)
{
    for (auto& seen : nodes_) {
        if (seen.info.ip == node.ip) {
            seen.info = node;
            seen.lastSeenMs = now;
            return;
        }
    }
    if (nodes_.size() >= kMaxNodes) {
        // Replace the node that has been silent the longest.
        nodes_.erase(std::max_element(
            nodes_.begin(), nodes_.end(),
            [&](const SeenNode& a, const SeenNode& b) {
                return now - a.lastSeenMs < now - b.lastSeenMs;
            }));
    }
    nodes_.push_back({node, now});
}

void ArtNetLink::sendPoll(uint32_t now)
{
    uint8_t packet[kArtPollSize];
    const auto length = encodeArtPoll(packet, sizeof packet);
    socket_.sendTo(pollAddress_, kArtNetPort, packet, length);
    // A unicast target may not receive subnet broadcasts (other subnet,
    // AIR2DMX hotspot at 2.0.0.1), so ask it directly as well.
    if (target_.ip != pollAddress_)
        socket_.sendTo(target_.ip, kArtNetPort, packet, length);
    lastPollMs_ = now;
    pollDue_ = false;
}

void ArtNetLink::sendFrame(uint32_t now)
{
    // Sequence runs 1...255; 0 would tell receivers to ignore ordering.
    sequence_ = sequence_ == 255 ? 1 : uint8_t(sequence_ + 1);
    const auto length =
        encodeArtDmx(buffer_.data(), buffer_.size(), target_.universe,
                     sequence_, frame_.data(), kDmxSlots);
    if (socket_.sendTo(target_.ip, kArtNetPort, buffer_.data(), length))
        ++framesSent_;
    else
        ++sendErrors_;
    lastFrameMs_ = now;
    dirty_ = false;
}

const SeenNode* ArtNetLink::targetNode() const
{
    for (const auto& seen : nodes_)
        if (seen.info.ip == target_.ip) return &seen;
    // Broadcast target: any node that outputs our universe.
    for (const auto& seen : nodes_)
        for (uint16_t output : seen.info.outputs)
            if (output == target_.universe) return &seen;
    return nullptr;
}

LinkState ArtNetLink::state() const
{
    const SeenNode* node = targetNode();
    if (!node) return LinkState::Searching;
    const uint32_t age = clock_.millis() - node->lastSeenMs;
    return age <= timing_.nodeTimeoutMs ? LinkState::Online
                                        : LinkState::Lost;
}

} // namespace auto_artnet
