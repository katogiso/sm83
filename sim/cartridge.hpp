#pragma once
#include <cstdint>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

namespace dmg {
class Cartridge {
    std::vector<uint8_t> rom, ram;
    bool mbc1, enabled = false, mode = false;
    unsigned low = 1, high = 0;
public:
    explicit Cartridge(std::istream& input) : rom(std::istreambuf_iterator<char>(input), {}) {
        if (rom.size() < 32768 || rom.size() % 16384)
            throw std::runtime_error("Expected a Game Boy ROM in 16 KiB banks");
        unsigned type = rom[0x147];
        if (type > 3 || rom[0x143] == 0xc0)
            throw std::runtime_error("Supported cartridges: DMG ROM-only and MBC1");
        mbc1 = type != 0;
        if (type >= 2) {
            constexpr unsigned sizes[] = {0,2048,8192,32768};
            if (rom[0x149] >= 4) throw std::runtime_error("Unsupported MBC1 RAM size");
            ram.resize(sizes[rom[0x149]],255);
        }
    }
    bool checksum_zero() const { return rom[0x14d] == 0; }
    unsigned ram_index(unsigned a) const {
        return ((mode ? high : 0)*8192 + a-0xa000) % ram.size();
    }
    uint8_t read(unsigned a) const {
        if (a < 0x8000) {
            unsigned bank = a < 0x4000 ? (mode ? high<<5 : 0) : (high<<5) | low;
            return rom[(bank*16384 + (a & 16383)) % rom.size()];
        }
        if (a >= 0xa000 && a < 0xc000 && enabled && !ram.empty()) return ram[ram_index(a)];
        return 255;
    }
    void write(unsigned a, unsigned v) {
        if (!mbc1) return;
        if (a < 0x2000) enabled = (v & 15) == 10;
        else if (a < 0x4000) { low = v & 31; if (!low) low = 1; }
        else if (a < 0x6000) high = v & 3;
        else if (a < 0x8000) mode = v & 1;
        else if (a >= 0xa000 && a < 0xc000 && enabled && !ram.empty()) ram[ram_index(a)] = v;
    }
};
}
