#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace auto_artnet {

constexpr std::size_t kDmxSlots = 512;

// One DMX512 universe (slot data only, start code is implied 0x00).
// Addresses are 1-based like on a lighting desk.
class DmxUniverse {
public:
    DmxUniverse() { clear(); }

    void clear() { slots_.fill(0); }

    bool set(uint16_t address, uint8_t value)
    {
        if (address < 1 || address > kDmxSlots) return false;
        slots_[address - 1] = value;
        return true;
    }

    uint8_t get(uint16_t address) const
    {
        if (address < 1 || address > kDmxSlots) return 0;
        return slots_[address - 1];
    }

    const uint8_t* data() const { return slots_.data(); }
    static constexpr uint16_t size() { return kDmxSlots; }

private:
    std::array<uint8_t, kDmxSlots> slots_;
};

} // namespace auto_artnet
