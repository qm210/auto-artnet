#pragma once

// The only seam between the shared core and a concrete platform.
// ESP32-C3 (src/esp32) and Windows (src/windows) implement these
// interfaces; unit tests use the fakes in test/fakes.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace auto_artnet {

struct Ipv4 {
    std::array<uint8_t, 4> octets{};

    static constexpr Ipv4 of(uint8_t a, uint8_t b, uint8_t c, uint8_t d)
    {
        return Ipv4{{a, b, c, d}};
    }
    bool isZero() const { return !(octets[0] | octets[1] |
                                   octets[2] | octets[3]); }
    bool operator==(const Ipv4& other) const
    {
        return octets == other.octets;
    }
    bool operator!=(const Ipv4& other) const { return !(*this == other); }

    std::string toString() const;
    // Strict dotted quad, e.g. "2.255.255.255"; no hostnames.
    static bool parse(const std::string& text, Ipv4& out);
};

// Wall clock time in the controller's local time zone.
struct LocalTime {
    uint8_t weekday = 0;        // 0 = Sunday ... 6 = Saturday
    uint32_t secondsOfDay = 0;  // 0 ... 86399
};

class IUdpSocket {
public:
    virtual ~IUdpSocket() = default;
    virtual bool sendTo(const Ipv4& address, uint16_t port,
                        const uint8_t* data, std::size_t length) = 0;
    // Non-blocking. Returns datagram size, 0 if nothing is pending.
    virtual int receive(uint8_t* data, std::size_t capacity,
                        Ipv4& sender) = 0;
};

class IClock {
public:
    virtual ~IClock() = default;
    // Monotonic milliseconds; wraps after ~49 days (handled by callers).
    virtual uint32_t millis() = 0;
    // False while the wall clock is unknown (e.g. SNTP not synced yet).
    virtual bool localTime(LocalTime& out) = 0;
};

class ISettingsStore {
public:
    virtual ~ISettingsStore() = default;
    virtual bool load(std::string& json) = 0;
    virtual bool save(const std::string& json) = 0;
};

struct HostStatus {
    std::string platform;      // "esp32c3" or "windows"
    std::string hostname;
    std::string localIp;
    bool networkUp = false;
    bool hasRssi = false;
    int rssi = 0;              // dBm, Wi-Fi only
};

class IHost {
public:
    virtual ~IHost() = default;
    virtual HostStatus status() = 0;
    // Destination for ArtPoll discovery (subnet or limited broadcast).
    virtual Ipv4 broadcastAddress() = 0;
};

} // namespace auto_artnet
