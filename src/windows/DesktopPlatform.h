#pragma once

// Clock, settings file and host info for the desktop build.

#include <chrono>
#include <string>

#include <auto_artnet/Platform.h>

namespace auto_artnet::desktop {

// Uses the PC's local time zone and DST rules; always "synced".
class SystemClock : public IClock {
public:
    uint32_t millis() override;
    bool localTime(LocalTime& out) override;

private:
    std::chrono::steady_clock::time_point start_ =
        std::chrono::steady_clock::now();
};

// Settings JSON in a plain file next to where the program runs.
class FileSettingsStore : public ISettingsStore {
public:
    explicit FileSettingsStore(std::string path) : path_(std::move(path)) {}
    bool load(std::string& json) override;
    bool save(const std::string& json) override;
    const std::string& path() const { return path_; }

private:
    std::string path_;
};

class DesktopHost : public IHost {
public:
    explicit DesktopHost(Ipv4 broadcast);
    HostStatus status() override;
    Ipv4 broadcastAddress() override { return broadcast_; }

private:
    Ipv4 broadcast_;
    std::string hostname_;
    std::string localIp_;
};

} // namespace auto_artnet::desktop
