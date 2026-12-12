#include "SocketUdp.h"

#include <climits>

#ifdef _WIN32
#include <mswsock.h>
#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif
#endif

namespace auto_artnet::desktop {

bool SocketUdp::open(const Ipv4& localAddress, uint16_t port)
{
    socket_ = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socket_ == kNoSocket) {
        error_ = socketError("socket");
        return false;
    }
    int enabled = 1;
    const char* flag = reinterpret_cast<const char*>(&enabled);
#ifdef _WIN32
    // Fail clearly if another application already owns this endpoint.
    if (setsockopt(socket_, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, flag,
                   sizeof enabled) != 0) {
        error_ = socketError("setsockopt(SO_EXCLUSIVEADDRUSE)");
        return false;
    }
    // Otherwise an ICMP "port unreachable" from an absent node makes
    // the next recvfrom() fail with WSAECONNRESET.
    BOOL report = FALSE;
    DWORD unused = 0;
    WSAIoctl(socket_, SIO_UDP_CONNRESET, &report, sizeof report, nullptr,
             0, &unused, nullptr, nullptr);
#endif
    if (setsockopt(socket_, SOL_SOCKET, SO_BROADCAST, flag,
                   sizeof enabled) != 0) {
        error_ = socketError("setsockopt(SO_BROADCAST)");
        return false;
    }
    const auto local = endpoint(localAddress, port);
    if (::bind(socket_, reinterpret_cast<const sockaddr*>(&local),
               sizeof local) != 0) {
        error_ = socketError("bind");
        return false;
    }
    if (!setNonBlocking(socket_)) {
        error_ = socketError("non-blocking mode");
        return false;
    }
    return true;
}

bool SocketUdp::sendTo(const Ipv4& address, uint16_t port,
                       const uint8_t* data, std::size_t length)
{
    if (!data || length > INT_MAX) return false;
    const auto remote = endpoint(address, port);
    const auto sent = ::sendto(
        socket_, reinterpret_cast<const char*>(data), int(length), 0,
        reinterpret_cast<const sockaddr*>(&remote), sizeof remote);
    if (sent != int(length)) {
        error_ = socketError("sendto");
        return false;
    }
    return true;
}

int SocketUdp::receive(uint8_t* data, std::size_t capacity, Ipv4& sender)
{
    if (!data || capacity > INT_MAX) return 0;
    sockaddr_in remote{};
    socklen_type length = sizeof remote;
    const int received = int(recvfrom(
        socket_, reinterpret_cast<char*>(data), int(capacity), 0,
        reinterpret_cast<sockaddr*>(&remote), &length));
    if (received < 0) {
        const int error = lastSocketError();
        // Oversized datagrams are irrelevant here; just drop them.
        if (!wouldBlock(error)) error_ = socketError("recvfrom");
        return 0;
    }
    sender = toIpv4(remote);
    return received;
}

} // namespace auto_artnet::desktop
