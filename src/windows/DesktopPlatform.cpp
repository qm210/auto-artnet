#include "DesktopPlatform.h"

#include <cstdio>
#include <ctime>
#include <fstream>
#include <sstream>

#include "Net.h"

namespace auto_artnet::desktop {

uint32_t SystemClock::millis()
{
    using namespace std::chrono;
    return uint32_t(
        duration_cast<milliseconds>(steady_clock::now() - start_).count());
}

bool SystemClock::localTime(LocalTime& out)
{
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    if (localtime_s(&local, &now) != 0) return false;
#else
    if (!localtime_r(&now, &local)) return false;
#endif
    out.weekday = uint8_t(local.tm_wday);
    out.secondsOfDay =
        uint32_t(local.tm_hour * 3600 + local.tm_min * 60 + local.tm_sec);
    return true;
}

bool FileSettingsStore::load(std::string& json)
{
    std::ifstream file(path_, std::ios::binary);
    if (!file) return false;
    std::ostringstream text;
    text << file.rdbuf();
    json = text.str();
    return true;
}

bool FileSettingsStore::save(const std::string& json)
{
    // Write a temp file first, so a crash never leaves half a file.
    const std::string temp = path_ + ".tmp";
    {
        std::ofstream file(temp, std::ios::binary | std::ios::trunc);
        if (!(file << json)) return false;
    }
    std::remove(path_.c_str());  // rename() does not replace on Windows
    return std::rename(temp.c_str(), path_.c_str()) == 0;
}

DesktopHost::DesktopHost(Ipv4 broadcast) : broadcast_(broadcast)
{
    char name[256] = {};
    hostname_ = gethostname(name, sizeof name - 1) == 0 ? name : "unknown";

    // Ask the routing table which local address faces the network:
    // connect() on UDP sends nothing, it only picks the interface.
    localIp_ = "unknown";
    const socket_t probe = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (probe == kNoSocket) return;
    const auto remote = endpoint(Ipv4::of(192, 0, 2, 1), 9);
    sockaddr_in local{};
    socklen_type length = sizeof local;
    if (::connect(probe, reinterpret_cast<const sockaddr*>(&remote),
                  sizeof remote) == 0 &&
        ::getsockname(probe, reinterpret_cast<sockaddr*>(&local),
                      &length) == 0)
        localIp_ = toIpv4(local).toString();
    closeSocket(probe);
}

HostStatus DesktopHost::status()
{
    HostStatus s;
#ifdef _WIN32
    s.platform = "windows";
#else
    s.platform = "desktop";  // the same build on Linux/macOS
#endif
    s.hostname = hostname_;
    s.localIp = localIp_;
    s.networkUp = true;
    return s;
}

} // namespace auto_artnet::desktop
