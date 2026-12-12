#include "HttpServer.h"

#include <cctype>
#include <cstdlib>
#include <cstring>

namespace auto_artnet::desktop {

namespace {

constexpr std::size_t kMaxRequest = 64 * 1024;
constexpr unsigned kClientTimeoutMs = 2000;

const char* reason(int status)
{
    switch (status) {
    case 200: return "OK";
    case 400: return "Bad Request";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 413: return "Payload Too Large";
    default: return "Error";
    }
}

void setTimeout(socket_t s, unsigned ms)
{
#ifdef _WIN32
    DWORD value = ms;
#else
    timeval value{};
    value.tv_sec = long(ms / 1000);
    value.tv_usec = long(ms % 1000) * 1000;
#endif
    const char* raw = reinterpret_cast<const char*>(&value);
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, raw, sizeof value);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, raw, sizeof value);
}

bool sendAll(socket_t s, const char* data, std::size_t length)
{
    while (length) {
        const int chunk = length > 65536 ? 65536 : int(length);
        const int sent = int(::send(s, data, chunk, 0));
        if (sent <= 0) return false;
        data += sent;
        length -= std::size_t(sent);
    }
    return true;
}

void respond(socket_t s, const HttpResponse& response)
{
    std::string head = "HTTP/1.1 " + std::to_string(response.status) +
                       " " + reason(response.status) + "\r\n";
    head += "Content-Type: " + std::string(response.contentType) + "\r\n";
    head += "Content-Length: " + std::to_string(response.size()) + "\r\n";
    head += "Cache-Control: no-store\r\nConnection: close\r\n\r\n";
    if (sendAll(s, head.data(), head.size()))
        sendAll(s, response.data(), response.size());
}

// Case-insensitive header lookup within the header block.
std::string header(const std::string& head, const char* name)
{
    const std::size_t nameLength = std::strlen(name);
    std::size_t line = head.find("\r\n");
    while (line != std::string::npos && line + 2 < head.size()) {
        const std::size_t start = line + 2;
        const std::size_t end = head.find("\r\n", start);
        const std::string text = head.substr(start, end - start);
        if (text.size() > nameLength && text[nameLength] == ':') {
            bool match = true;
            for (std::size_t i = 0; i < nameLength && match; ++i)
                match = std::tolower(text[i]) == std::tolower(name[i]);
            if (match) {
                std::size_t v = nameLength + 1;
                while (v < text.size() && text[v] == ' ') ++v;
                return text.substr(v);
            }
        }
        line = end;
    }
    return {};
}

} // namespace

bool HttpServer::listen(const Ipv4& address, uint16_t port)
{
    listener_ = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener_ == kNoSocket) {
        error_ = socketError("socket");
        return false;
    }
#ifndef _WIN32
    // Allow quick restarts while old connections sit in TIME_WAIT.
    // (On Windows SO_REUSEADDR would allow port hijacking; skip it.)
    int enabled = 1;
    setsockopt(listener_, SOL_SOCKET, SO_REUSEADDR, &enabled,
               sizeof enabled);
#endif
    const auto local = endpoint(address, port);
    if (::bind(listener_, reinterpret_cast<const sockaddr*>(&local),
               sizeof local) != 0) {
        error_ = socketError("bind");
        return false;
    }
    if (::listen(listener_, 8) != 0) {
        error_ = socketError("listen");
        return false;
    }
    return true;
}

void HttpServer::poll(unsigned timeoutMs)
{
    fd_set readable;
    FD_ZERO(&readable);
    FD_SET(listener_, &readable);
    timeval timeout{};
    timeout.tv_sec = long(timeoutMs / 1000);
    timeout.tv_usec = long(timeoutMs % 1000) * 1000;
#ifdef _WIN32
    const int ready = select(0, &readable, nullptr, nullptr, &timeout);
#else
    const int ready =
        select(int(listener_) + 1, &readable, nullptr, nullptr, &timeout);
#endif
    if (ready <= 0) return;
    const socket_t client = ::accept(listener_, nullptr, nullptr);
    if (client == kNoSocket) return;
    setTimeout(client, kClientTimeoutMs);
    serve(client);
    closeSocket(client);
}

void HttpServer::serve(socket_t client)
{
    std::string data;
    char chunk[4096];
    std::size_t headEnd = std::string::npos;
    std::size_t bodyLength = 0;
    while (true) {
        if (headEnd == std::string::npos) {
            headEnd = data.find("\r\n\r\n");
            if (headEnd != std::string::npos) {
                const std::string length =
                    header(data.substr(0, headEnd + 2), "Content-Length");
                bodyLength = std::strtoul(length.c_str(), nullptr, 10);
                if (bodyLength > kMaxRequest) {
                    HttpResponse tooLarge;
                    tooLarge.status = 413;
                    tooLarge.body = "{\"error\":\"request too large\"}";
                    respond(client, tooLarge);
                    return;
                }
            }
        }
        if (headEnd != std::string::npos &&
            data.size() >= headEnd + 4 + bodyLength)
            break;
        if (data.size() > kMaxRequest + 8192) return;
        const int received = int(::recv(client, chunk, sizeof chunk, 0));
        if (received <= 0) return;  // closed or timed out
        data.append(chunk, std::size_t(received));
    }

    // Request line: METHOD SP PATH[?query] SP VERSION
    HttpRequest request;
    const std::size_t lineEnd = data.find("\r\n");
    const std::size_t space1 = data.find(' ');
    const std::size_t space2 = data.find(' ', space1 + 1);
    if (space1 == std::string::npos || space2 == std::string::npos ||
        space2 > lineEnd) {
        HttpResponse bad;
        bad.status = 400;
        bad.body = "{\"error\":\"malformed request\"}";
        respond(client, bad);
        return;
    }
    request.method = data.substr(0, space1);
    request.path = data.substr(space1 + 1, space2 - space1 - 1);
    const std::size_t query = request.path.find('?');
    if (query != std::string::npos) request.path.resize(query);
    request.body = data.substr(headEnd + 4, bodyLength);
    respond(client, handler_(request));
}

} // namespace auto_artnet::desktop
