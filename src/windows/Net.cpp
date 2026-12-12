#include "Net.h"

#include <cerrno>
#include <stdexcept>

namespace auto_artnet::desktop {

NetSession::NetSession()
{
#ifdef _WIN32
    WSADATA data{};
    if (const int status = WSAStartup(MAKEWORD(2, 2), &data))
        throw std::runtime_error("WSAStartup failed: " +
                                 std::to_string(status));
#endif
}

NetSession::~NetSession()
{
#ifdef _WIN32
    WSACleanup();
#endif
}

void closeSocket(socket_t s)
{
    if (s == kNoSocket) return;
#ifdef _WIN32
    closesocket(s);
#else
    close(s);
#endif
}

bool setNonBlocking(socket_t s)
{
#ifdef _WIN32
    u_long enabled = 1;
    return ioctlsocket(s, FIONBIO, &enabled) == 0;
#else
    const int flags = fcntl(s, F_GETFL, 0);
    return flags >= 0 && fcntl(s, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
}

int lastSocketError()
{
#ifdef _WIN32
    return WSAGetLastError();
#else
    return errno;
#endif
}

bool wouldBlock(int error)
{
#ifdef _WIN32
    return error == WSAEWOULDBLOCK || error == WSAEINTR;
#else
    return error == EWOULDBLOCK || error == EAGAIN || error == EINTR;
#endif
}

std::string socketError(const char* operation)
{
    return std::string(operation) + " failed (socket error " +
           std::to_string(lastSocketError()) + ")";
}

sockaddr_in endpoint(const Ipv4& ip, uint16_t port)
{
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    const auto& b = ip.octets;
    address.sin_addr.s_addr =
        htonl(uint32_t(b[0]) << 24 | uint32_t(b[1]) << 16 |
              uint32_t(b[2]) << 8 | uint32_t(b[3]));
    return address;
}

Ipv4 toIpv4(const sockaddr_in& address)
{
    const uint32_t ip = ntohl(address.sin_addr.s_addr);
    return Ipv4::of(uint8_t(ip >> 24), uint8_t(ip >> 16), uint8_t(ip >> 8),
                    uint8_t(ip));
}

} // namespace auto_artnet::desktop
