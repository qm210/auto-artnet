// auto-artnet desktop build: the same controller as the ESP32-C3
// firmware, with the web UI at http://127.0.0.1:8080/ by default.

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include <auto_artnet/App.h>
#include <auto_artnet/ArtNetProtocol.h>

#include "DesktopPlatform.h"
#include "HttpServer.h"
#include "Net.h"
#include "SocketUdp.h"

using namespace auto_artnet;
using namespace auto_artnet::desktop;

namespace {

volatile std::sig_atomic_t running = 1;

void stop(int) { running = 0; }

struct Options {
    Ipv4 bind = Ipv4::of(0, 0, 0, 0);
    Ipv4 broadcast = Ipv4::of(255, 255, 255, 255);
    Ipv4 httpBind = Ipv4::of(127, 0, 0, 1);
    uint16_t httpPort = 8080;
    std::string config = "auto-artnet.json";
    bool help = false;
};

void usage()
{
    std::puts(
        "Usage: auto-artnet [options]\n"
        "  --http-port N      web UI port (default 8080)\n"
        "  --http-bind IP     web UI interface (default 127.0.0.1;\n"
        "                     0.0.0.0 makes it reachable from the LAN)\n"
        "  --bind IP          Art-Net interface (default 0.0.0.0)\n"
        "  --broadcast IP     ArtPoll destination (default\n"
        "                     255.255.255.255, e.g. 192.168.0.255)\n"
        "  --config FILE      settings file (default auto-artnet.json)");
}

bool parseOptions(int argc, char** argv, Options& o)
{
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            o.help = true;
            return false;
        }
        if (i + 1 >= argc) {
            std::fprintf(stderr, "missing value for %s\n", arg.c_str());
            return false;
        }
        const std::string value = argv[++i];
        bool ok = true;
        if (arg == "--http-port") {
            const long port = std::strtol(value.c_str(), nullptr, 10);
            ok = port > 0 && port < 65536;
            o.httpPort = uint16_t(port);
        } else if (arg == "--http-bind") {
            ok = Ipv4::parse(value, o.httpBind);
        } else if (arg == "--bind") {
            ok = Ipv4::parse(value, o.bind);
        } else if (arg == "--broadcast") {
            ok = Ipv4::parse(value, o.broadcast);
        } else if (arg == "--config") {
            o.config = value;
        } else {
            ok = false;
        }
        if (!ok) {
            std::fprintf(stderr, "invalid option %s %s\n", arg.c_str(),
                         value.c_str());
            return false;
        }
    }
    return true;
}

} // namespace

int main(int argc, char** argv)
{
    Options options;
    if (!parseOptions(argc, argv, options)) {
        usage();
        return options.help ? 0 : 2;
    }
    std::signal(SIGINT, stop);
    std::signal(SIGTERM, stop);

    try {
        NetSession net;
        SocketUdp udp;
        if (!udp.open(options.bind, kArtNetPort)) {
            std::fprintf(stderr,
                         "Art-Net port %u: %s\n"
                         "Is another Art-Net program running?\n",
                         unsigned(kArtNetPort), udp.error().c_str());
            return 1;
        }
        SystemClock clock;
        FileSettingsStore store(options.config);
        DesktopHost host(options.broadcast);
        App app(udp, clock, store, host);
        app.begin();

        HttpServer http([&](const HttpRequest& request) {
            return app.handleHttp(request);
        });
        if (!http.listen(options.httpBind, options.httpPort)) {
            std::fprintf(stderr, "web UI port %u: %s\n",
                         unsigned(options.httpPort), http.error().c_str());
            return 1;
        }

        const auto& target = app.settings().node;
        std::printf("auto-artnet running\n"
                    "  web UI     http://%s:%u/\n"
                    "  settings   %s\n"
                    "  Art-Net    universe %u -> %s, ArtPoll -> %s\n"
                    "Press Ctrl+C to stop.\n",
                    options.httpBind.isZero()
                        ? "127.0.0.1"
                        : options.httpBind.toString().c_str(),
                    unsigned(options.httpPort), store.path().c_str(),
                    unsigned(target.universe),
                    target.ip.toString().c_str(),
                    options.broadcast.toString().c_str());
        std::fflush(stdout);

        while (running) {
            app.loop();
            // Sleeps up to 5 ms unless a browser request arrives.
            http.poll(5);
        }
        std::puts("stopped");
    } catch (const std::exception& e) {
        std::fprintf(stderr, "fatal: %s\n", e.what());
        return 1;
    }
    return 0;
}
