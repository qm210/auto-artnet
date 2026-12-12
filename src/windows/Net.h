#pragma once

// Winsock on Windows, BSD sockets elsewhere (lets the same "windows"
// environment build and run on Linux/macOS for development and CI).

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using socket_t = SOCKET;
using socklen_type = int;
constexpr socket_t kNoSocket = INVALID_SOCKET;
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
using socket_t = int;
using socklen_type = socklen_t;
constexpr socket_t kNoSocket = -1;
#endif

#include <string>

#include <auto_artnet/Platform.h>

namespace auto_artnet::desktop {

// Calls WSAStartup / WSACleanup; a no-op on POSIX.
class NetSession {
public:
    NetSession();
    ~NetSession();
    NetSession(const NetSession&) = delete;
    NetSession& operator=(const NetSession&) = delete;
};

void closeSocket(socket_t s);
bool setNonBlocking(socket_t s);
int lastSocketError();
bool wouldBlock(int error);
std::string socketError(const char* operation);

sockaddr_in endpoint(const Ipv4& ip, uint16_t port);
Ipv4 toIpv4(const sockaddr_in& address);

} // namespace auto_artnet::desktop
