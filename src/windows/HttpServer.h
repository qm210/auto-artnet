#pragma once

#include <functional>
#include <string>

#include <auto_artnet/WebApi.h>

#include "Net.h"

namespace auto_artnet::desktop {

// Deliberately tiny HTTP/1.1 server for the local web UI: one request
// per connection, handled synchronously inside poll(). Good enough for
// a browser on the same PC or LAN; not meant for the open internet.
class HttpServer {
public:
    using Handler = std::function<HttpResponse(const HttpRequest&)>;

    explicit HttpServer(Handler handler) : handler_(std::move(handler)) {}
    ~HttpServer() { closeSocket(listener_); }
    HttpServer(const HttpServer&) = delete;
    HttpServer& operator=(const HttpServer&) = delete;

    bool listen(const Ipv4& address, uint16_t port);
    // Waits up to `timeoutMs` for a connection and serves it. Doubles
    // as the main loop's sleep, so the loop does not spin a CPU core.
    void poll(unsigned timeoutMs);
    const std::string& error() const { return error_; }

private:
    void serve(socket_t client);

    Handler handler_;
    socket_t listener_ = kNoSocket;
    std::string error_;
};

} // namespace auto_artnet::desktop
