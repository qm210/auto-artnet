#pragma once

// ESP32-C3 adapters for the shared core (Arduino framework).

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <cstring>  // for memcpy in BootStateStore

#include <auto_artnet/Platform.h>

namespace auto_artnet::esp32 {

inline Ipv4 toIpv4(const IPAddress& a)
{
    return Ipv4::of(a[0], a[1], a[2], a[3]);
}

class EspUdpSocket : public IUdpSocket {
public:
    explicit EspUdpSocket(uint16_t port) : port_(port) {}

    bool sendTo(const Ipv4& address, uint16_t port, const uint8_t* data,
                std::size_t length) override
    {
        if (!ensureOpen()) return false;
        const auto& b = address.octets;
        if (!udp_.beginPacket(IPAddress(b[0], b[1], b[2], b[3]), port))
            return false;
        udp_.write(data, length);
        return udp_.endPacket() == 1;
    }

    int receive(uint8_t* data, std::size_t capacity, Ipv4& sender) override
    {
        if (!ensureOpen()) return 0;
        const int size = udp_.parsePacket();
        if (size <= 0) return 0;
        sender = toIpv4(udp_.remoteIP());
        // Excess bytes of oversized packets are dropped by parsePacket().
        return udp_.read(data, capacity);
    }

private:
    // lwIP sockets need a connected interface; open lazily.
    bool ensureOpen()
    {
        if (!open_ && WiFi.status() == WL_CONNECTED)
            open_ = udp_.begin(port_) == 1;
        return open_;
    }

    WiFiUDP udp_;
    uint16_t port_;
    bool open_ = false;
};

// millis() plus SNTP wall clock; the time zone is a POSIX TZ string.
class EspClock : public IClock {
public:
    void begin(const char* timeZone, const char* ntpServer)
    {
        configTzTime(timeZone, ntpServer, "pool.ntp.org");
    }

    uint32_t millis() override { return ::millis(); }

    bool localTime(LocalTime& out) override
    {
        const time_t now = time(nullptr);
        // Before the first SNTP reply the clock starts near 1970.
        if (now < 1700000000) return false;
        tm local{};
        localtime_r(&now, &local);
        out.weekday = uint8_t(local.tm_wday);
        out.secondsOfDay = uint32_t(local.tm_hour * 3600 +
                                    local.tm_min * 60 + local.tm_sec);
        return true;
    }
};

// Settings JSON in NVS flash. Only written on "Save settings".
class NvsSettingsStore : public ISettingsStore {
public:
    bool load(std::string& json) override
    {
        Preferences prefs;
        if (!prefs.begin(kNamespace, true)) return false;
        const String text = prefs.getString(kKey, "");
        prefs.end();
        if (text.isEmpty()) return false;
        json.assign(text.c_str(), text.length());
        return true;
    }

    bool save(const std::string& json) override
    {
        Preferences prefs;
        if (!prefs.begin(kNamespace, false)) return false;
        const size_t written = prefs.putString(kKey, json.c_str());
        prefs.end();
        return written == json.size();
    }

private:
    static constexpr const char* kNamespace = "auto-artnet";
    static constexpr const char* kKey = "settings";
};

class EspHost : public IHost {
public:
    explicit EspHost(const char* hostname) : hostname_(hostname) {}

    HostStatus status() override
    {
        HostStatus s;
        s.platform = "esp32c3";
        s.hostname = hostname_;
        s.networkUp = WiFi.status() == WL_CONNECTED;
        s.localIp = WiFi.localIP().toString().c_str();
        if (s.networkUp) {
            s.hasRssi = true;
            s.rssi = WiFi.RSSI();
        }
        return s;
    }

    Ipv4 broadcastAddress() override
    {
        if (WiFi.status() != WL_CONNECTED)
            return Ipv4::of(255, 255, 255, 255);
        const uint32_t ip = WiFi.localIP();
        const uint32_t mask = WiFi.subnetMask();
        return toIpv4(IPAddress(ip | ~mask));
    }

private:
    const char* hostname_;
};

} // namespace auto_artnet::esp32

// A/B firmware boot state: tracks active slot, upload slot, and boot failures
// Stored in NVS under key "aa_boot" (auto-artnet prefix prevents collision)
class BootStateStore {
public:
    struct BootState {
        uint8_t active_slot;    // 0 or 1
        uint8_t upload_slot;    // 0 or 1
        uint16_t boot_counter;  // 0 = healthy
        uint8_t _pad;
    };

    BootStateStore() {}

    bool load(BootState& state)
    {
        Preferences prefs;
        if (!prefs.begin("aa_boot", true)) {
            // Default to slot 0 active, slot 1 for uploads, counter 0
            state.active_slot = 0;
            state.upload_slot = 1;
            state.boot_counter = 0;
            state._pad = 0;
            return false;
        }
        const uint32_t data = prefs.getUInt("state", 0xFFFFFFFF);
        prefs.end();
        if (data == 0xFFFFFFFF) {
            // No saved state - defaults
            state.active_slot = 0;
            state.upload_slot = 1;
            state.boot_counter = 0;
            state._pad = 0;
            return false;
        }
        // Copy 4 bytes into struct (compact representation)
        memcpy(&state, &data, sizeof(uint32_t));
        return true;
    }

    bool save(const BootState& state)
    {
        Preferences prefs;
        if (!prefs.begin("aa_boot", false)) return false;
        bool ok = prefs.putBytes("state", &state, sizeof(state));
        prefs.end();
        return ok;
    }
};

