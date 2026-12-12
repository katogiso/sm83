#pragma once
#include <stdexcept>

namespace reference {
enum Op {
    ADD, ADC, SUB, SBC, AND, XOR, OR, CP, INC, DEC, CPL, SCF, CCF, DAA,
    RLCA, RRCA, RLA, RRA, CB
};

struct Result {
    int value;
    int f;
    bool write;
};

constexpr int Z = 128, N = 64, H = 32, C = 16;

inline Result computed(int value, int flags) {
    value &= 255;
    return {value, flags | (value == 0 ? Z : 0), true};
}

// Correct the tens first. Adding 96 leaves the units digit unchanged.
inline Result decimal(int a, int f) {
    if (f & N) {
        if (f & H) a -= 6;
        if (f & C) a -= 96;
        return computed(a, f & (N | C));
    }
    bool carry = (f & C) || a >= 154;
    if (carry) a += 96;
    if ((f & H) || a % 16 >= 10) a += 6;
    return computed(a, carry ? C : 0);
}

inline Result extended(int code, int a, int f) {
    const int mask = 1 << ((code / 8) % 8);
    if (code >= 192) return {a | mask, f, true};
    if (code >= 128) return {a & ~mask, f, true};
    if (code >= 64) return {a, (f & C) | H | ((a & mask) ? 0 : Z), false};

    const int left = a >= 128 ? C : 0;
    const int right = a % 2 ? C : 0;
    switch (code / 8) {
        case 0: return computed(a * 2 + a / 128, left);
        case 1: return computed(a / 2 + (a % 2) * 128, right);
        case 2: return computed(a * 2 + !!(f & C), left);
        case 3: return computed(a / 2 + ((f & C) ? 128 : 0), right);
        case 4: return computed(a * 2, left);
        case 5: return computed(a / 2 + (a & 128), right);
        case 6: return computed(a / 16 + (a % 16) * 16, 0);
        case 7: return computed(a / 2, right);
        default: throw std::invalid_argument("CB opcode");
    }
}

inline Result evaluate(Op op, int a, int b, int f, int code) {
    switch (op) {
        case ADD: case ADC: case SUB: case SBC: case CP: {
            const bool sub = op == SUB || op == SBC || op == CP;
            const int k = (op == ADC || op == SBC) && (f & C);
            const int r = sub ? a - b - k : a + b + k;
            // The XOR at bit 4 reveals the carry/borrow into that bit.
            int flags = sub ? N : 0;
            if ((a ^ b ^ (r & 255)) & 16) flags |= H;
            if (r < 0 || r > 255) flags |= C;
            Result out = computed(r, flags);
            if (op == CP) return {a, out.f, false};
            return out;
        }
        case AND: return computed(a & b, H);
        case XOR: return computed(a ^ b, 0);
        case OR:  return computed(a | b, 0);
        case INC: return computed(a + 1, (f & C) | ((a + 1) % 16 == 0 ? H : 0));
        case DEC: return computed(a - 1, (f & C) | N | (a % 16 == 0 ? H : 0));
        case CPL: return {255 - a, f | N | H, true};
        case SCF: return {a, (f & Z) | C, false};
        case CCF: return {a, (f & Z) | ((f ^ C) & C), false};
        case DAA: return decimal(a, f);
        case RLCA: case RRCA: case RLA: case RRA: {
            Result out = extended((op - RLCA) * 8, a, f);
            out.f &= ~Z;
            return out;
        }
        case CB: return extended(code, a, f);
    }
    throw std::invalid_argument("ALU operation");
}
} // namespace reference
