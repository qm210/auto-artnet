#pragma once

#include <string>

#include <auto_artnet/Platform.h>

#include "Net.h"

namespace auto_artnet::desktop {

// Non-blocking UDP socket for Art-Net. Exclusive bind (no
// SO_REUSEADDR), so a second program on port 6454 fails loudly
// instead of silently stealing ArtPollReplies.
class SocketUdp : public IUdpSocket {
public:
    SocketUdp() = default;
    ~SocketUdp() override { closeSocket(socket_); }
    SocketUdp(const SocketUdp&) = delete;
    SocketUdp& operator=(const SocketUdp&) = delete;

    bool open(const Ipv4& localAddress, uint16_t port);
    bool sendTo(const Ipv4& address, uint16_t port, const uint8_t* data,
                std::size_t length) override;
    int receive(uint8_t* data, std::size_t capacity,
                Ipv4& sender) override;
    const std::string& error() const { return error_; }

private:
    socket_t socket_ = kNoSocket;
    std::string error_;
};

} // namespace auto_artnet::desktop
