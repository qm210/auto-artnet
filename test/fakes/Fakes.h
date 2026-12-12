#pragma once

// In-memory stand-ins for the platform interfaces.

#include <cstring>
#include <deque>
#include <string>
#include <vector>

#include <auto_artnet/ArtNetProtocol.h>
#include <auto_artnet/Platform.h>

namespace fakes {

using namespace auto_artnet;

struct Datagram {
    Ipv4 address;
    uint16_t port;
    std::vector<uint8_t> data;

    uint16_t opCode() const { return artNetOpCode(data.data(), data.size()); }
};

class FakeUdp : public IUdpSocket {
public:
    std::vector<Datagram> sent;
    std::deque<Datagram> inbox;
    bool failSends = false;

    bool sendTo(const Ipv4& address, uint16_t port, const uint8_t* data,
                std::size_t length) override
    {
        if (failSends) return false;
        sent.push_back({address, port, {data, data + length}});
        return true;
    }

    int receive(uint8_t* data, std::size_t capacity, Ipv4& sender) override
    {
        if (inbox.empty()) return 0;
        const Datagram d = inbox.front();
        inbox.pop_front();
        const std::size_t n = d.data.size() < capacity ? d.data.size()
                                                       : capacity;
        std::memcpy(data, d.data.data(), n);
        sender = d.address;
        return int(n);
    }

    std::size_t count(uint16_t opCode) const
    {
        std::size_t n = 0;
        for (const auto& d : sent) n += d.opCode() == opCode;
        return n;
    }

    const Datagram* last(uint16_t opCode) const
    {
        for (auto it = sent.rbegin(); it != sent.rend(); ++it)
            if (it->opCode() == opCode) return &*it;
        return nullptr;
    }
};

class FakeClock : public IClock {
public:
    uint32_t ms = 1000;
    bool synced = true;
    LocalTime local{1, 12 * 3600};

    uint32_t millis() override { return ms; }
    bool localTime(LocalTime& out) override
    {
        out = local;
        return synced;
    }
    void advance(uint32_t delta)
    {
        ms += delta;
        local.secondsOfDay += delta / 1000;
    }
};

class MemoryStore : public ISettingsStore {
public:
    std::string json;
    bool has = false;
    int saves = 0;

    bool load(std::string& out) override
    {
        out = json;
        return has;
    }
    bool save(const std::string& in) override
    {
        json = in;
        has = true;
        ++saves;
        return true;
    }
};

class FakeHost : public IHost {
public:
    HostStatus status() override
    {
        HostStatus s;
        s.platform = "test";
        s.hostname = "fake";
        s.localIp = "10.0.0.2";
        s.networkUp = true;
        return s;
    }
    Ipv4 broadcastAddress() override { return Ipv4::of(10, 0, 0, 255); }
};

// Minimal ArtPollReply as an AIR2DMX-like node would send it.
inline Datagram pollReply(Ipv4 ip, const char* name, uint8_t universe = 0,
                          std::size_t length = 239)
{
    std::vector<uint8_t> p(239, 0);
    std::memcpy(p.data(), "Art-Net", 8);
    p[8] = 0x00;
    p[9] = 0x21;
    std::memcpy(&p[10], ip.octets.data(), 4);
    p[14] = 0x36;  // port 6454, little endian
    p[15] = 0x19;
    p[16] = 1;     // firmware 1.2
    p[17] = 2;
    std::strncpy(reinterpret_cast<char*>(&p[26]), name, 17);
    std::strncpy(reinterpret_cast<char*>(&p[44]), "Long name", 63);
    std::strncpy(reinterpret_cast<char*>(&p[108]), "#0001 [0001] OK", 63);
    p[173] = 1;     // one port
    p[174] = 0x80;  // ... that outputs DMX
    p[190] = universe;
    const uint8_t mac[6] = {0xAA, 0xBB, 0xCC, 0x01, 0x02, 0x03};
    std::memcpy(&p[201], mac, 6);
    p.resize(length);  // simulate short replies of older nodes
    return {ip, kArtNetPort, p};
}

} // namespace fakes
