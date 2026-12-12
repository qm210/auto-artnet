#pragma once

// Platform-neutral HTTP layer: each platform's web server only copies
// method, path and body into HttpRequest and writes HttpResponse back.

#include <cstddef>
#include <string>

namespace auto_artnet {

class App;

struct HttpRequest {
    std::string method;  // "GET", "POST", "PUT", ...
    std::string path;    // without query string, e.g. "/api/state"
    std::string body;
};

struct HttpResponse {
    int status = 200;
    const char* contentType = "application/json";
    std::string body;
    // Large constant bodies (the web page) are served without copying.
    const char* staticBody = nullptr;
    std::size_t staticLength = 0;

    const char* data() const { return staticBody ? staticBody : body.data(); }
    std::size_t size() const
    {
        return staticBody ? staticLength : body.size();
    }
};

//   GET  /               web UI
//   GET  /api/state      connection, nodes, output, clock, schedule
//   GET  /api/config     settings JSON
//   PUT  /api/config     replace (partial) settings, persisted
//   POST /api/color      {"r":..,"g":..,"b":..,"a":..,"w":..,"uv":..}
//   POST /api/fade       fade object, or {"index": n} for a saved fade
//   POST /api/discover   send an ArtPoll now
HttpResponse handleWebRequest(App& app, const HttpRequest& request);

} // namespace auto_artnet
