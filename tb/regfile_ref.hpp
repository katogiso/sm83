#pragma once
#include <array>
#include <cstdint>

namespace regref {
enum Write { None, Byte, Pair };
struct Input {
    bool reset = false, ce = true, checksum = false;
    Write write = None;
    int byte = 0, pair = 0, data = 0;
    bool flags_we = false, sp_we = false, pc_we = false;
    int flags = 0, sp = 0, pc = 0;
};

// Byte array order B,C,D,E,H,L,F,A. Slot 6 is private to the model.
struct State {
    std::array<uint8_t, 8> r{};
    int sp = 0, pc = 0;

    void step(const Input& in, bool skip) {
        if (in.reset) {
            *this = {};
            if (skip) {
                r = {0, 19, 0, 216, 1, 77, 176, 1};
                if (in.checksum) r[6] = 128;
                sp = 65534;
                pc = 256;
            }
            return;
        }
        if (!in.ce) return;
        if (in.write == Byte && in.byte != 6) r[in.byte] = in.data & 255;
        if (in.write == Pair) {
            const int high = in.pair == 3 ? 7 : in.pair * 2;
            r[high] = in.data >> 8;
            r[high ^ 1] = in.data & 255;
        }
        if (in.flags_we && !(in.write == Pair && in.pair == 3))
            r[6] = in.flags * 16;
        r[6] &= 0xf0;
        if (in.sp_we) sp = in.sp;
        if (in.pc_we) pc = in.pc;
    }

    std::array<int, 6> words() const {
        return {256*r[7]+r[6], 256*r[0]+r[1], 256*r[2]+r[3], 256*r[4]+r[5], sp, pc};
    }
};
} // namespace regref
